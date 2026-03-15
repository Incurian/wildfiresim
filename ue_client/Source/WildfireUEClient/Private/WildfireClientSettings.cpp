#include "WildfireClientSettings.h"

UWildfireClientSettings::UWildfireClientSettings()
    : Host(TEXT("127.0.0.1")),
      Port(43030),
      bAutoConnectOnStartup(true),
      ResponseTimeoutMs(4000),
      MaxMessagesPerTick(32),
      WorldToCentimeters(100.0),
      FrontSampleSphereRadiusCm(250.0),
      MaxRenderedFrontSamples(1024),
      CommandDistanceM(150.0),
      DozerLineLengthM(200.0),
      DozerLineWidthM(25.0) {
}

FName UWildfireClientSettings::GetCategoryName() const {
  return TEXT("Project");
}
