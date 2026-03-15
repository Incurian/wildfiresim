#pragma once

#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "Misc/Optional.h"

namespace WildfireUEClient {

inline constexpr TCHAR kBridgeProtocolVersion[] = TEXT("wf_bridge_v1");

struct FWildfireBounds2D {
  FVector2D MinM {ForceInitToZero};
  FVector2D MaxM {ForceInitToZero};
  bool bValid {false};
};

struct FWildfireFrontSample {
  FVector2D WorldPositionM {ForceInitToZero};
  double IntensityKwpm {};
  double RosMps {};
};

struct FWildfireSummary {
  double SimTimeSeconds {};
  int32 ActiveTileCount {};
  int32 BurningCellCount {};
  int32 BurnedCellCount {};
  double BurnedAreaAcres {};
  double ActiveFirelineLengthM {};
  int32 QueuedCommandCount {};
};

struct FWildfireFrame {
  uint64 Revision {};
  double SimTimeSeconds {};
  FWildfireBounds2D ActiveBoundsM;
  TArray<FWildfireFrontSample> FrontSamples;
  FWildfireSummary Summary;
};

struct FWildfireWelcomeMessage {
  FString SessionId;
  FString ServerName;
  FString FrameDelivery {TEXT("latest_only")};
};

struct FWildfireAttachedMessage {
  double SimTimeSeconds {};
  FString FrameDelivery {TEXT("latest_only")};
};

struct FWildfirePongMessage {
  TOptional<double> ClientTimeSeconds;
  double ServerTimeSeconds {};
};

struct FWildfireCommandAckMessage {
  bool bAccepted {false};
  FString Reason;
  FString Label;
  double ApplyTimeSeconds {};
};

struct FWildfireProtocolErrorMessage {
  FString Code;
  FString Message;
};

struct FWildfireWireMessage {
  FString Type;
  FString Id;
  TOptional<FString> CorrelationId;
  TSharedPtr<FJsonObject> Payload;
};

bool ParseWireMessage(const FString& Line, FWildfireWireMessage& OutMessage, FString& OutError);
bool ParseWelcomePayload(const TSharedPtr<FJsonObject>& Payload, FWildfireWelcomeMessage& OutMessage, FString& OutError);
bool ParseAttachedPayload(const TSharedPtr<FJsonObject>& Payload, FWildfireAttachedMessage& OutMessage, FString& OutError);
bool ParsePongPayload(const TSharedPtr<FJsonObject>& Payload, FWildfirePongMessage& OutMessage, FString& OutError);
bool ParseCommandAckPayload(const TSharedPtr<FJsonObject>& Payload, FWildfireCommandAckMessage& OutMessage, FString& OutError);
bool ParseProtocolErrorPayload(const TSharedPtr<FJsonObject>& Payload, FWildfireProtocolErrorMessage& OutMessage, FString& OutError);
bool ParseFramePayload(const TSharedPtr<FJsonObject>& Payload, FWildfireFrame& OutFrame, FString& OutError);

FString MakeHelloMessage(const FString& Id, const FString& ClientName);
FString MakeAttachMessage(const FString& Id, bool bIncludeTilePayloads);
FString MakePingMessage(const FString& Id, double ClientTimeSeconds);
FString MakeIgnitePointCommandMessage(const FString& Id, const FVector2D& CenterM, double RadiusM, const FString& Label);
FString MakeDozerLineCommandMessage(
  const FString& Id,
  const FVector2D& StartM,
  const FVector2D& EndM,
  double WidthM,
  const FString& Label
);

}  // namespace WildfireUEClient
