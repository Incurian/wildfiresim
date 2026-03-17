#include "WildfireClientSubsystem.h"

#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WildfireClientSettings.h"
#include "WildfireUEClient.h"

namespace {

bool ShouldAutoConnectOnStartup(const UWildfireClientSettings& Settings) {
  // Command-line switches intentionally override project settings, with WfNoAutoConnect winning last.
  bool bShouldAutoConnect = Settings.bAutoConnectOnStartup;
  if (FParse::Param(FCommandLine::Get(), TEXT("WfAutoConnect")) || FParse::Param(FCommandLine::Get(), TEXT("WfSmoke"))) {
    bShouldAutoConnect = true;
  }

  if (FParse::Param(FCommandLine::Get(), TEXT("WfNoAutoConnect"))) {
    bShouldAutoConnect = false;
  }

  return bShouldAutoConnect;
}

}  // namespace

void UWildfireClientSubsystem::Initialize(FSubsystemCollectionBase& Collection) {
  Super::Initialize(Collection);

  ResetClientState();
  bSmokeMode = FParse::Param(FCommandLine::Get(), TEXT("WfSmoke"));

  const UWildfireClientSettings* Settings = GetDefault<UWildfireClientSettings>();
  if (Settings != nullptr) {
    MaxMessagesPerTick = FMath::Max(1, Settings->MaxMessagesPerTick);
    bAutoConnectDesired = ShouldAutoConnectOnStartup(*Settings);
  }

  if (!TickHandle.IsValid()) {
    TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UWildfireClientSubsystem::HandleTicker));
  }

  UE_LOG(LogWildfireUEClient, Log, TEXT("Wildfire client subsystem initialized smoke=%s"), bSmokeMode ? TEXT("true") : TEXT("false"));

  if (bAutoConnectDesired && !ConnectToConfiguredServer()) {
    NextConnectAttemptSeconds = FPlatformTime::Seconds() + 1.0;
    UE_LOG(LogWildfireUEClient, Warning, TEXT("Wildfire initial auto-connect failed: %s"), *LastError);
  }
}

void UWildfireClientSubsystem::Deinitialize() {
  UE_LOG(LogWildfireUEClient, Log, TEXT("Wildfire client subsystem deinitialized"));

  if (TickHandle.IsValid()) {
    FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
    TickHandle.Reset();
  }

  DisconnectFromServer();
  NetworkClient.Reset();

  Super::Deinitialize();
}

bool UWildfireClientSubsystem::ConnectToConfiguredServer() {
  WildfireUEClient::FWildfireNetworkClientConfig Config = BuildConfiguredServerConfig();
  if (!NetworkClient.IsValid()) {
    NetworkClient = MakeUnique<WildfireUEClient::FWildfireNetworkClient>();
  }

  DisconnectFromServer();
  SetConnectionState(EWildfireClientConnectionState::Connecting);
  if (!NetworkClient->Connect(Config, LastError)) {
    SetConnectionState(EWildfireClientConnectionState::Error);
    return false;
  }

  WelcomeMessage = NetworkClient->GetWelcome();
  AttachedMessage = NetworkClient->GetAttached();
  SetConnectionState(EWildfireClientConnectionState::Connected);
  UE_LOG(
    LogWildfireUEClient,
    Log,
    TEXT("Wildfire connected host=%s port=%d session_id=%s sim_time_s=%.3f"),
    *Config.Host,
    Config.Port,
    WelcomeMessage.IsSet() ? *WelcomeMessage->SessionId : TEXT("unknown"),
    AttachedMessage.IsSet() ? AttachedMessage->SimTimeSeconds : 0.0
  );
  return true;
}

bool UWildfireClientSubsystem::DisconnectFromServer() {
  if (NetworkClient.IsValid()) {
    NetworkClient->Disconnect();
  }

  ResetClientState();
  return true;
}

bool UWildfireClientSubsystem::SendPing() {
  if (!NetworkClient.IsValid() || !NetworkClient->IsConnected()) {
    LastError = TEXT("Wildfire client is not connected");
    return false;
  }

  FString MessageId;
  const double ClientTimeSeconds = FPlatformTime::Seconds();
  if (!NetworkClient->SendPing(ClientTimeSeconds, MessageId, LastError)) {
    RecordFailure(LastError);
    return false;
  }

  UE_LOG(LogWildfireUEClient, Log, TEXT("Wildfire ping sent message_id=%s client_time_s=%.3f"), *MessageId, ClientTimeSeconds);
  return true;
}

bool UWildfireClientSubsystem::SendIgnitePointCommand(const FVector2D& CenterM, double RadiusM, const FString& Label) {
  if (!NetworkClient.IsValid() || !NetworkClient->IsConnected()) {
    LastError = TEXT("Wildfire client is not connected");
    return false;
  }

  FString MessageId;
  if (!NetworkClient->SendIgnitePointCommand(CenterM, RadiusM, Label, MessageId, LastError)) {
    RecordFailure(LastError);
    return false;
  }

  UE_LOG(
    LogWildfireUEClient,
    Log,
    TEXT("Wildfire ignite_point submitted message_id=%s label=%s center_m=(%.2f, %.2f) radius_m=%.2f"),
    *MessageId,
    *Label,
    CenterM.X,
    CenterM.Y,
    RadiusM
  );
  return true;
}

bool UWildfireClientSubsystem::SendDozerLineCommand(
  const FVector2D& StartM,
  const FVector2D& EndM,
  double WidthM,
  const FString& Label
) {
  if (!NetworkClient.IsValid() || !NetworkClient->IsConnected()) {
    LastError = TEXT("Wildfire client is not connected");
    return false;
  }

  FString MessageId;
  if (!NetworkClient->SendDozerLineCommand(StartM, EndM, WidthM, Label, MessageId, LastError)) {
    RecordFailure(LastError);
    return false;
  }

  UE_LOG(
    LogWildfireUEClient,
    Log,
    TEXT("Wildfire dozer_line submitted message_id=%s label=%s start_m=(%.2f, %.2f) end_m=(%.2f, %.2f) width_m=%.2f"),
    *MessageId,
    *Label,
    StartM.X,
    StartM.Y,
    EndM.X,
    EndM.Y,
    WidthM
  );
  return true;
}

bool UWildfireClientSubsystem::GetLatestFrame(WildfireUEClient::FWildfireFrame& OutFrame) const {
  if (!bHasFrame) {
    return false;
  }

  OutFrame = LatestFrame;
  return true;
}

void UWildfireClientSubsystem::NotifyRenderUpdate(const uint64 Revision) {
  LatestRenderRevision = Revision;
  if (!bSmokeRenderUpdated) {
    bSmokeRenderUpdated = true;
  }

  MaybeFinishSmoke();
}

EWildfireClientConnectionState UWildfireClientSubsystem::GetConnectionState() const {
  return ConnectionState;
}

const FString& UWildfireClientSubsystem::GetLastError() const {
  return LastError;
}

uint64 UWildfireClientSubsystem::GetLatestRevision() const {
  return bHasFrame ? LatestFrame.Revision : 0;
}

double UWildfireClientSubsystem::GetLatestSimTimeSeconds() const {
  return bHasFrame ? LatestFrame.SimTimeSeconds : 0.0;
}

bool UWildfireClientSubsystem::HandleTicker(float DeltaTime) {
  static_cast<void>(DeltaTime);

  if (bAutoConnectDesired && (ConnectionState == EWildfireClientConnectionState::Disconnected || ConnectionState == EWildfireClientConnectionState::Error)) {
    const double NowSeconds = FPlatformTime::Seconds();
    if (NowSeconds >= NextConnectAttemptSeconds) {
      if (!ConnectToConfiguredServer()) {
        NextConnectAttemptSeconds = NowSeconds + 1.0;
        UE_LOG(LogWildfireUEClient, Warning, TEXT("Wildfire reconnect attempt failed: %s"), *LastError);
      } else {
        NextConnectAttemptSeconds = 0.0;
      }
    }
  }

  if (NetworkClient.IsValid() && NetworkClient->IsConnected()) {
    TArray<WildfireUEClient::FWildfireWireMessage> Messages;
    if (!NetworkClient->PollMessages(Messages, LastError)) {
      RecordFailure(LastError);
      return true;
    }

    // Latest-only delivery makes it safe to cap backlog work and favor recent frames.
    const int32 StartIndex = FMath::Max(0, Messages.Num() - MaxMessagesPerTick);
    for (int32 Index = StartIndex; Index < Messages.Num(); ++Index) {
      HandleWireMessage(Messages[Index]);
    }
  }

  return true;
}

void UWildfireClientSubsystem::ResetClientState() {
  ConnectionState = EWildfireClientConnectionState::Disconnected;
  WelcomeMessage.Reset();
  AttachedMessage.Reset();
  LastError.Reset();
  LatestFrame = WildfireUEClient::FWildfireFrame();
  MaxMessagesPerTick = FMath::Max(MaxMessagesPerTick, 1);
  bHasFrame = false;
  bSmokeCommandSent = false;
  bSmokeAckReceived = false;
  bSmokeRenderUpdated = false;
  bSmokeSuccessLogged = false;
  SmokeCommandId.Reset();
  LatestRenderRevision = 0;
}

void UWildfireClientSubsystem::SetConnectionState(const EWildfireClientConnectionState NewState) {
  ConnectionState = NewState;
}

void UWildfireClientSubsystem::RecordFailure(const FString& ErrorMessage) {
  LastError = ErrorMessage;
  SetConnectionState(EWildfireClientConnectionState::Error);
  if (NetworkClient.IsValid()) {
    NetworkClient->Disconnect();
  }

  UE_LOG(LogWildfireUEClient, Error, TEXT("Wildfire client failure: %s"), *LastError);
}

void UWildfireClientSubsystem::HandleWireMessage(const WildfireUEClient::FWildfireWireMessage& Message) {
  FString ErrorText;
  if (Message.Type == TEXT("frame")) {
    WildfireUEClient::FWildfireFrame ParsedFrame;
    if (!WildfireUEClient::ParseFramePayload(Message.Payload, ParsedFrame, ErrorText)) {
      RecordFailure(ErrorText);
      return;
    }

    const bool bFirstFrame = !bHasFrame;
    LatestFrame = MoveTemp(ParsedFrame);
    bHasFrame = true;
    SetConnectionState(EWildfireClientConnectionState::Streaming);

    if (bFirstFrame) {
      UE_LOG(
        LogWildfireUEClient,
        Log,
        TEXT("Wildfire frame received revision=%llu front_samples=%d sim_time_s=%.3f"),
        LatestFrame.Revision,
        LatestFrame.FrontSamples.Num(),
        LatestFrame.SimTimeSeconds
      );
    }

    MaybeSendSmokeCommand();
    MaybeFinishSmoke();
    return;
  }

  if (Message.Type == TEXT("command_ack")) {
    WildfireUEClient::FWildfireCommandAckMessage Ack;
    if (!WildfireUEClient::ParseCommandAckPayload(Message.Payload, Ack, ErrorText)) {
      RecordFailure(ErrorText);
      return;
    }

    UE_LOG(
      LogWildfireUEClient,
      Log,
      TEXT("Wildfire command ack label=%s accepted=%s apply_time_s=%.3f reason=%s"),
      *Ack.Label,
      Ack.bAccepted ? TEXT("true") : TEXT("false"),
      Ack.ApplyTimeSeconds,
      *Ack.Reason
    );

    if (Message.CorrelationId.IsSet() && Message.CorrelationId.GetValue() == SmokeCommandId) {
      if (!Ack.bAccepted) {
        RecordFailure(FString::Printf(TEXT("smoke command was rejected: %s"), *Ack.Reason));
        return;
      }
      bSmokeAckReceived = true;
      MaybeFinishSmoke();
    }
    return;
  }

  if (Message.Type == TEXT("pong")) {
    WildfireUEClient::FWildfirePongMessage Pong;
    if (!WildfireUEClient::ParsePongPayload(Message.Payload, Pong, ErrorText)) {
      RecordFailure(ErrorText);
      return;
    }

    UE_LOG(LogWildfireUEClient, Verbose, TEXT("Wildfire pong server_time_s=%.3f"), Pong.ServerTimeSeconds);
    return;
  }

  if (Message.Type == TEXT("protocol_error")) {
    WildfireUEClient::FWildfireProtocolErrorMessage ProtocolError;
    if (WildfireUEClient::ParseProtocolErrorPayload(Message.Payload, ProtocolError, ErrorText)) {
      RecordFailure(FString::Printf(TEXT("protocol_error=%s message=%s"), *ProtocolError.Code, *ProtocolError.Message));
    } else {
      RecordFailure(TEXT("received malformed protocol_error payload"));
    }
    return;
  }
}

void UWildfireClientSubsystem::MaybeSendSmokeCommand() {
  if (!bSmokeMode || !bHasFrame || bSmokeCommandSent || !NetworkClient.IsValid() || !NetworkClient->IsConnected()) {
    return;
  }

  // Smoke mode is a headless validation path, so choose a target near the current fire state.
  FVector2D TargetPointM = FVector2D::ZeroVector;
  if (!LatestFrame.FrontSamples.IsEmpty()) {
    TargetPointM = LatestFrame.FrontSamples[0].WorldPositionM;
  } else if (LatestFrame.ActiveBoundsM.bValid) {
    TargetPointM = 0.5 * (LatestFrame.ActiveBoundsM.MinM + LatestFrame.ActiveBoundsM.MaxM);
  }

  FString MessageId;
  if (!NetworkClient->SendIgnitePointCommand(TargetPointM, 20.0, SmokeCommandLabel, MessageId, LastError)) {
    RecordFailure(LastError);
    return;
  }

  SmokeCommandId = MessageId;
  bSmokeCommandSent = true;
  UE_LOG(
    LogWildfireUEClient,
    Log,
    TEXT("Wildfire smoke command submitted message_id=%s label=%s center_m=(%.2f, %.2f)"),
    *SmokeCommandId,
    *SmokeCommandLabel,
    TargetPointM.X,
    TargetPointM.Y
  );
}

void UWildfireClientSubsystem::MaybeFinishSmoke() {
  if (!bSmokeMode || bSmokeSuccessLogged || !bHasFrame || !bSmokeAckReceived || !bSmokeRenderUpdated) {
    return;
  }

  // Exit only after both the command ack and a rendered post-command frame have been observed.
  bSmokeSuccessLogged = true;
  UE_LOG(
    LogWildfireUEClient,
    Log,
    TEXT("Wildfire smoke success revision=%llu sim_time_s=%.3f render_revision=%llu"),
    LatestFrame.Revision,
    LatestFrame.SimTimeSeconds,
    LatestRenderRevision
  );
  FPlatformMisc::RequestExit(false);
}

WildfireUEClient::FWildfireNetworkClientConfig UWildfireClientSubsystem::BuildConfiguredServerConfig() const {
  WildfireUEClient::FWildfireNetworkClientConfig Config;
  const UWildfireClientSettings* Settings = GetDefault<UWildfireClientSettings>();
  if (Settings != nullptr) {
    Config.Host = Settings->Host;
    Config.Port = Settings->Port;
    Config.ResponseTimeoutMs = Settings->ResponseTimeoutMs;
  }

  FParse::Value(FCommandLine::Get(), TEXT("WfHost="), Config.Host);
  FParse::Value(FCommandLine::Get(), TEXT("WfPort="), Config.Port);
  FParse::Value(FCommandLine::Get(), TEXT("WfResponseTimeoutMs="), Config.ResponseTimeoutMs);
  Config.Port = FMath::Clamp(Config.Port, 1, 65535);
  Config.ResponseTimeoutMs = FMath::Max(Config.ResponseTimeoutMs, 1);
  return Config;
}
