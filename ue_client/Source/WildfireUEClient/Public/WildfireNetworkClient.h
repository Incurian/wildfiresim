#pragma once

#include "CoreMinimal.h"
#include "Misc/Optional.h"
#include "Templates/UniquePtr.h"

#include "WildfireProtocol.h"

namespace WildfireUEClient {

struct FWildfireNetworkClientConfig {
  FString Host {TEXT("127.0.0.1")};
  int32 Port {43030};
  int32 ResponseTimeoutMs {4000};
};

class FWildfireSocketConnection;

class WILDFIREUECLIENT_API FWildfireNetworkClient final {
 public:
  FWildfireNetworkClient();
  ~FWildfireNetworkClient();

  FWildfireNetworkClient(const FWildfireNetworkClient&) = delete;
  FWildfireNetworkClient& operator=(const FWildfireNetworkClient&) = delete;

  // Performs the hello/attach handshake and caches the welcome/attached responses.
  bool Connect(const FWildfireNetworkClientConfig& Config, FString& OutError);
  void Disconnect();

  bool IsConnected() const;
  const TOptional<FWildfireWelcomeMessage>& GetWelcome() const;
  const TOptional<FWildfireAttachedMessage>& GetAttached() const;

  bool SendPing(double ClientTimeSeconds, FString& OutMessageId, FString& OutError);
  bool SendIgnitePointCommand(
    const FVector2D& CenterM,
    double RadiusM,
    const FString& Label,
    FString& OutMessageId,
    FString& OutError
  );
  bool SendDozerLineCommand(
    const FVector2D& StartM,
    const FVector2D& EndM,
    double WidthM,
    const FString& Label,
    FString& OutMessageId,
    FString& OutError
  );

  // Drains currently available newline-delimited messages without waiting for new traffic.
  bool PollMessages(TArray<FWildfireWireMessage>& OutMessages, FString& OutError);

 private:
  FString NextMessageId();
  bool ReceiveExpectedType(
    const FString& ExpectedType,
    FWildfireWireMessage& OutMessage,
    FTimespan Timeout,
    FString& OutError
  );

  TUniquePtr<FWildfireSocketConnection> Connection;
  TOptional<FWildfireWelcomeMessage> WelcomeMessage;
  TOptional<FWildfireAttachedMessage> AttachedMessage;
  int32 ResponseTimeoutMs {4000};
  uint64 NextMessageSequence {1};
};

}  // namespace WildfireUEClient
