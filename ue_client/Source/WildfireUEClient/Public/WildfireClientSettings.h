#pragma once

#include "Engine/DeveloperSettings.h"

#include "WildfireClientSettings.generated.h"

UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Wildfire Client"))
class WILDFIREUECLIENT_API UWildfireClientSettings : public UDeveloperSettings {
  GENERATED_BODY()

 public:
  UWildfireClientSettings();

  virtual FName GetCategoryName() const override;

  UPROPERTY(Config, EditAnywhere, Category="Network")
  FString Host;

  UPROPERTY(Config, EditAnywhere, Category="Network", meta=(ClampMin="1", ClampMax="65535"))
  int32 Port;

  UPROPERTY(Config, EditAnywhere, Category="Network")
  bool bAutoConnectOnStartup;

  UPROPERTY(Config, EditAnywhere, Category="Network", meta=(ClampMin="1", ClampMax="60000"))
  int32 ResponseTimeoutMs;

  UPROPERTY(Config, EditAnywhere, Category="Network", meta=(ClampMin="1", ClampMax="256"))
  int32 MaxMessagesPerTick;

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
