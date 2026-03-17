#pragma once

#include "Engine/DeveloperSettings.h"

#include "WildfireClientSettings.generated.h"

UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Wildfire Client"))
class WILDFIREUECLIENT_API UWildfireClientSettings : public UDeveloperSettings {
  GENERATED_BODY()

 public:
  UWildfireClientSettings();

  virtual FName GetCategoryName() const override;

  // Host is passed to FInternetAddr::SetIp(), so use a numeric IPv4 address only. -WfHost= overrides this.
  UPROPERTY(Config, EditAnywhere, Category="Network")
  FString Host;

  UPROPERTY(Config, EditAnywhere, Category="Network", meta=(ClampMin="1", ClampMax="65535"))
  int32 Port;

  // Baseline only: -WfAutoConnect and -WfSmoke force connects, while -WfNoAutoConnect wins as an explicit opt-out.
  UPROPERTY(Config, EditAnywhere, Category="Network")
  bool bAutoConnectOnStartup;

  // Applies to the welcome/attached handshake waits during Connect(); frame polling is opportunistic.
  UPROPERTY(Config, EditAnywhere, Category="Network", meta=(ClampMin="1", ClampMax="60000"))
  int32 ResponseTimeoutMs;

  // The client processes only the newest N buffered messages per tick and skips older backlog.
  UPROPERTY(Config, EditAnywhere, Category="Network", meta=(ClampMin="1", ClampMax="256"))
  int32 MaxMessagesPerTick;

  // Must match the bridge's meter-based world coordinates for both rendering and authored commands.
  UPROPERTY(Config, EditAnywhere, Category="Rendering", meta=(ClampMin="0.001"))
  double WorldToCentimeters;

  UPROPERTY(Config, EditAnywhere, Category="Rendering", meta=(ClampMin="1.0"))
  double FrontSampleSphereRadiusCm;

  UPROPERTY(Config, EditAnywhere, Category="Rendering", meta=(ClampMin="1", ClampMax="5000"))
  int32 MaxRenderedFrontSamples;

  UPROPERTY(Config, EditAnywhere, Category="Observer", meta=(ClampMin="0.0"))
  double CommandDistanceM;

  UPROPERTY(Config, EditAnywhere, Category="Observer", meta=(ClampMin="0.0"))
  double DozerLineLengthM;

  UPROPERTY(Config, EditAnywhere, Category="Observer", meta=(ClampMin="0.0"))
  double DozerLineWidthM;
};
