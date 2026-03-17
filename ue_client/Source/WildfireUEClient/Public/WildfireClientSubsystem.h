#pragma once

#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Templates/UniquePtr.h"

#include "WildfireNetworkClient.h"
#include "WildfireClientSubsystem.generated.h"

UENUM(BlueprintType)
enum class EWildfireClientConnectionState : uint8 {
  Disconnected = 0 UMETA(DisplayName="Disconnected"),
  Connecting = 1 UMETA(DisplayName="Connecting"),
  Connected = 2 UMETA(DisplayName="Connected"),
  Streaming = 3 UMETA(DisplayName="Streaming"),
  Error = 4 UMETA(DisplayName="Error")
};

UCLASS()
class WILDFIREUECLIENT_API UWildfireClientSubsystem : public UGameInstanceSubsystem {
  GENERATED_BODY()

 public:
  virtual void Initialize(FSubsystemCollectionBase& Collection) override;
  virtual void Deinitialize() override;

  bool ConnectToConfiguredServer();
  bool DisconnectFromServer();
  bool SendPing();
  bool SendIgnitePointCommand(const FVector2D& CenterM, double RadiusM, const FString& Label);
  bool SendDozerLineCommand(const FVector2D& StartM, const FVector2D& EndM, double WidthM, const FString& Label);
  // Returns the latest cached frame only; older revisions are intentionally overwritten.
  bool GetLatestFrame(WildfireUEClient::FWildfireFrame& OutFrame) const;
  // Render actors call this after presenting a revision so smoke mode can verify real rendering.
  void NotifyRenderUpdate(uint64 Revision);

  EWildfireClientConnectionState GetConnectionState() const;
  const FString& GetLastError() const;
  uint64 GetLatestRevision() const;
  double GetLatestSimTimeSeconds() const;

 private:
  bool HandleTicker(float DeltaTime);
  void ResetClientState();
  void SetConnectionState(EWildfireClientConnectionState NewState);
  void RecordFailure(const FString& ErrorMessage);
  void HandleWireMessage(const WildfireUEClient::FWildfireWireMessage& Message);
  void MaybeSendSmokeCommand();
  void MaybeFinishSmoke();
  WildfireUEClient::FWildfireNetworkClientConfig BuildConfiguredServerConfig() const;

  EWildfireClientConnectionState ConnectionState {EWildfireClientConnectionState::Disconnected};
  TUniquePtr<WildfireUEClient::FWildfireNetworkClient> NetworkClient;
  TOptional<WildfireUEClient::FWildfireWelcomeMessage> WelcomeMessage;
  TOptional<WildfireUEClient::FWildfireAttachedMessage> AttachedMessage;
  WildfireUEClient::FWildfireFrame LatestFrame;
  FString LastError;
  int32 MaxMessagesPerTick {32};
  bool bHasFrame {false};
  bool bAutoConnectDesired {false};
  double NextConnectAttemptSeconds {};
  bool bSmokeMode {false};
  bool bSmokeCommandSent {false};
  bool bSmokeAckReceived {false};
  bool bSmokeRenderUpdated {false};
  bool bSmokeSuccessLogged {false};
  FString SmokeCommandId;
  FString SmokeCommandLabel {TEXT("wildfire-ue-smoke-ignite")};
  uint64 LatestRenderRevision {};
  FTSTicker::FDelegateHandle TickHandle;
};
