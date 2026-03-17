#include "WildfireNetworkClient.h"

#include "Containers/StringConv.h"
#include "HAL/PlatformTime.h"
#include "IPAddress.h"
#include "SocketSubsystem.h"
#include "Sockets.h"

namespace WildfireUEClient {

namespace {

constexpr int32 kSocketReadChunkBytes = 64 * 1024;

FString DescribeSocketError(ISocketSubsystem* SocketSubsystem, const TCHAR* Prefix) {
  if (SocketSubsystem == nullptr) {
    return FString::Printf(TEXT("%s failed because the socket subsystem is unavailable"), Prefix);
  }

  return FString::Printf(TEXT("%s failed: %s"), Prefix, SocketSubsystem->GetSocketError(SocketSubsystem->GetLastErrorCode()));
}

}  // namespace

class FWildfireSocketConnection final {
 public:
  ~FWildfireSocketConnection() {
    Close();
  }

  bool Connect(const FString& Host, const int32 Port, const FString& DebugName, FString& OutError) {
    Close();

    SocketSubsystem = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
    if (SocketSubsystem == nullptr) {
      OutError = TEXT("socket subsystem is unavailable");
      return false;
    }

    if (Port <= 0 || Port > 65535) {
      OutError = FString::Printf(TEXT("invalid port %d"), Port);
      return false;
    }

    const TSharedRef<FInternetAddr> Address = SocketSubsystem->CreateInternetAddr();
    bool bValidHost = false;
    Address->SetIp(*Host, bValidHost);
    Address->SetPort(Port);
    if (!bValidHost) {
      OutError = FString::Printf(TEXT("invalid IPv4 host %s"), *Host);
      return false;
    }

    Socket = SocketSubsystem->CreateSocket(NAME_Stream, DebugName, NAME_None);
    if (Socket == nullptr) {
      OutError = DescribeSocketError(SocketSubsystem, TEXT("CreateSocket"));
      return false;
    }

    Socket->SetNoDelay(true);
    Socket->SetNonBlocking(false);

    if (!Socket->Connect(*Address)) {
      OutError = DescribeSocketError(SocketSubsystem, TEXT("Connect"));
      Close();
      return false;
    }

    return true;
  }

  void Close() {
    ReceiveBuffer.Reset();
    if (Socket != nullptr && SocketSubsystem != nullptr) {
      Socket->Close();
      SocketSubsystem->DestroySocket(Socket);
    }

    Socket = nullptr;
    SocketSubsystem = nullptr;
  }

  bool IsOpen() const {
    return Socket != nullptr;
  }

  bool SendLine(const FString& Line, FString& OutError) const {
    if (Socket == nullptr) {
      OutError = TEXT("socket is closed");
      return false;
    }

    FTCHARToUTF8 Utf8(*Line);
    TArray<uint8> Bytes;
    Bytes.Append(reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length());
    Bytes.Add(static_cast<uint8>('\n'));

    int32 TotalSent = 0;
    while (TotalSent < Bytes.Num()) {
      int32 SentThisCall = 0;
      if (!Socket->Send(Bytes.GetData() + TotalSent, Bytes.Num() - TotalSent, SentThisCall)) {
        OutError = DescribeSocketError(SocketSubsystem, TEXT("Send"));
        return false;
      }

      if (SentThisCall <= 0) {
        OutError = TEXT("send returned zero bytes");
        return false;
      }

      TotalSent += SentThisCall;
    }

    return true;
  }

  bool ReceiveLineBlocking(FString& OutLine, const FTimespan Timeout, FString& OutError) {
    const double DeadlineSeconds = FPlatformTime::Seconds() + Timeout.GetTotalSeconds();
    TArray<FString> Lines;
    while (true) {
      if (!DrainBufferedLines(Lines)) {
        OutError = TEXT("failed to decode buffered protocol line");
        return false;
      }
      if (!Lines.IsEmpty()) {
        OutLine = MoveTemp(Lines[0]);
        return true;
      }

      if (!WaitUntilReadable(DeadlineSeconds, OutError)) {
        return false;
      }

      if (!ReadOnce(OutError)) {
        return false;
      }
    }
  }

  bool ReceiveAvailableLines(TArray<FString>& OutLines, FString& OutError) {
    OutLines.Reset();
    if (Socket == nullptr) {
      OutError = TEXT("socket is closed");
      return false;
    }

    if (!DrainBufferedLines(OutLines)) {
      OutError = TEXT("failed to decode buffered protocol line");
      return false;
    }

    uint32 PendingData = 0;
    while (Socket->HasPendingData(PendingData) && PendingData > 0U) {
      if (!ReadOnce(OutError)) {
        return false;
      }
      if (!DrainBufferedLines(OutLines)) {
        OutError = TEXT("failed to decode buffered protocol line");
        return false;
      }
    }

    return true;
  }

 private:
  bool WaitUntilReadable(const double DeadlineSeconds, FString& OutError) const {
    if (Socket == nullptr) {
      OutError = TEXT("socket is closed");
      return false;
    }

    while (true) {
      const double RemainingSeconds = DeadlineSeconds - FPlatformTime::Seconds();
      if (RemainingSeconds <= 0.0) {
        OutError = TEXT("timed out waiting for socket data");
        return false;
      }

      if (Socket->Wait(ESocketWaitConditions::WaitForRead, FTimespan::FromSeconds(RemainingSeconds))) {
        return true;
      }

      if (Socket->GetConnectionState() != ESocketConnectionState::SCS_Connected) {
        OutError = TEXT("socket disconnected while waiting for data");
        return false;
      }
    }
  }

  bool ReadOnce(FString& OutError) {
    if (Socket == nullptr) {
      OutError = TEXT("socket is closed");
      return false;
    }

    TArray<uint8> Chunk;
    Chunk.SetNumUninitialized(kSocketReadChunkBytes);

    int32 BytesRead = 0;
    if (!Socket->Recv(Chunk.GetData(), Chunk.Num(), BytesRead)) {
      OutError = DescribeSocketError(SocketSubsystem, TEXT("Recv"));
      return false;
    }

    if (BytesRead <= 0) {
      OutError = TEXT("peer closed the socket");
      return false;
    }

    ReceiveBuffer.Append(Chunk.GetData(), BytesRead);
    return true;
  }

  bool DrainBufferedLines(TArray<FString>& OutLines) {
    while (true) {
      int32 NewlineIndex = INDEX_NONE;
      for (int32 Index = 0; Index < ReceiveBuffer.Num(); ++Index) {
        if (ReceiveBuffer[Index] == static_cast<uint8>('\n')) {
          NewlineIndex = Index;
          break;
        }
      }

      if (NewlineIndex == INDEX_NONE) {
        return true;
      }

      // The bridge is UTF-8 newline-delimited JSON, so decode one complete line at a time.
      int32 LineLength = NewlineIndex;
      if (LineLength > 0 && ReceiveBuffer[LineLength - 1] == static_cast<uint8>('\r')) {
        --LineLength;
      }

      const ANSICHAR* LineStart = reinterpret_cast<const ANSICHAR*>(ReceiveBuffer.GetData());
      FUTF8ToTCHAR Converted(LineStart, LineLength);
      OutLines.Add(FString(Converted.Length(), Converted.Get()));
      ReceiveBuffer.RemoveAt(0, NewlineIndex + 1, EAllowShrinking::No);
    }
  }

  ISocketSubsystem* SocketSubsystem {};
  FSocket* Socket {};
  TArray<uint8> ReceiveBuffer;
};

FWildfireNetworkClient::FWildfireNetworkClient() = default;

FWildfireNetworkClient::~FWildfireNetworkClient() {
  Disconnect();
}

bool FWildfireNetworkClient::Connect(const FWildfireNetworkClientConfig& Config, FString& OutError) {
  Disconnect();

  ResponseTimeoutMs = Config.ResponseTimeoutMs;
  if (ResponseTimeoutMs <= 0) {
    OutError = TEXT("response timeout must be positive");
    return false;
  }

  Connection = MakeUnique<FWildfireSocketConnection>();
  if (!Connection->Connect(Config.Host, Config.Port, TEXT("WildfireBridge"), OutError)) {
    Disconnect();
    return false;
  }

  // Match the bridge contract exactly: hello first, attach second, then normal message polling.
  FString MessageId = NextMessageId();
  if (!Connection->SendLine(MakeHelloMessage(MessageId, TEXT("wildfire_ue_client")), OutError)) {
    Disconnect();
    return false;
  }

  FWildfireWireMessage WelcomeWire;
  if (!ReceiveExpectedType(TEXT("welcome"), WelcomeWire, FTimespan::FromMilliseconds(ResponseTimeoutMs), OutError) ||
      !ParseWelcomePayload(WelcomeWire.Payload, WelcomeMessage.Emplace(), OutError)) {
    Disconnect();
    return false;
  }

  MessageId = NextMessageId();
  // Request the lightweight stream only; this UE client does not consume tile payloads.
  if (!Connection->SendLine(MakeAttachMessage(MessageId, false), OutError)) {
    Disconnect();
    return false;
  }

  FWildfireWireMessage AttachedWire;
  if (!ReceiveExpectedType(TEXT("attached"), AttachedWire, FTimespan::FromMilliseconds(ResponseTimeoutMs), OutError) ||
      !ParseAttachedPayload(AttachedWire.Payload, AttachedMessage.Emplace(), OutError)) {
    Disconnect();
    return false;
  }

  return true;
}

void FWildfireNetworkClient::Disconnect() {
  AttachedMessage.Reset();
  WelcomeMessage.Reset();
  if (Connection.IsValid()) {
    Connection->Close();
    Connection.Reset();
  }
}

bool FWildfireNetworkClient::IsConnected() const {
  return Connection.IsValid() && Connection->IsOpen();
}

const TOptional<FWildfireWelcomeMessage>& FWildfireNetworkClient::GetWelcome() const {
  return WelcomeMessage;
}

const TOptional<FWildfireAttachedMessage>& FWildfireNetworkClient::GetAttached() const {
  return AttachedMessage;
}

bool FWildfireNetworkClient::SendPing(double ClientTimeSeconds, FString& OutMessageId, FString& OutError) {
  if (!IsConnected()) {
    OutError = TEXT("client is not connected");
    return false;
  }

  OutMessageId = NextMessageId();
  return Connection->SendLine(MakePingMessage(OutMessageId, ClientTimeSeconds), OutError);
}

bool FWildfireNetworkClient::SendIgnitePointCommand(
  const FVector2D& CenterM,
  double RadiusM,
  const FString& Label,
  FString& OutMessageId,
  FString& OutError
) {
  if (!IsConnected()) {
    OutError = TEXT("client is not connected");
    return false;
  }

  OutMessageId = NextMessageId();
  return Connection->SendLine(MakeIgnitePointCommandMessage(OutMessageId, CenterM, RadiusM, Label), OutError);
}

bool FWildfireNetworkClient::SendDozerLineCommand(
  const FVector2D& StartM,
  const FVector2D& EndM,
  double WidthM,
  const FString& Label,
  FString& OutMessageId,
  FString& OutError
) {
  if (!IsConnected()) {
    OutError = TEXT("client is not connected");
    return false;
  }

  OutMessageId = NextMessageId();
  return Connection->SendLine(MakeDozerLineCommandMessage(OutMessageId, StartM, EndM, WidthM, Label), OutError);
}

bool FWildfireNetworkClient::PollMessages(TArray<FWildfireWireMessage>& OutMessages, FString& OutError) {
  OutMessages.Reset();
  if (!IsConnected()) {
    OutError = TEXT("client is not connected");
    return false;
  }

  TArray<FString> Lines;
  if (!Connection->ReceiveAvailableLines(Lines, OutError)) {
    return false;
  }

  OutMessages.Reserve(Lines.Num());
  for (const FString& Line : Lines) {
    FWildfireWireMessage Message;
    if (!ParseWireMessage(Line, Message, OutError)) {
      return false;
    }
    OutMessages.Add(MoveTemp(Message));
  }

  return true;
}

FString FWildfireNetworkClient::NextMessageId() {
  return FString::Printf(TEXT("ue-%llu"), NextMessageSequence++);
}

bool FWildfireNetworkClient::ReceiveExpectedType(
  const FString& ExpectedType,
  FWildfireWireMessage& OutMessage,
  const FTimespan Timeout,
  FString& OutError
) {
  FString Line;
  if (!Connection->ReceiveLineBlocking(Line, Timeout, OutError)) {
    return false;
  }

  if (!ParseWireMessage(Line, OutMessage, OutError)) {
    return false;
  }

  if (OutMessage.Type == TEXT("protocol_error")) {
    FWildfireProtocolErrorMessage ProtocolError;
    if (ParseProtocolErrorPayload(OutMessage.Payload, ProtocolError, OutError)) {
      OutError = FString::Printf(TEXT("protocol_error=%s message=%s"), *ProtocolError.Code, *ProtocolError.Message);
    }
    return false;
  }

  if (OutMessage.Type != ExpectedType) {
    OutError = FString::Printf(TEXT("received unexpected message type '%s', expected '%s'"), *OutMessage.Type, *ExpectedType);
    return false;
  }

  return true;
}

}  // namespace WildfireUEClient
