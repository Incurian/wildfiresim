#include "WildfireRenderActor.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "WildfireClientSettings.h"
#include "WildfireClientSubsystem.h"
#include "WildfireUEClient.h"

AWildfireRenderActor::AWildfireRenderActor() {
  PrimaryActorTick.bCanEverTick = true;

  SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
  SetRootComponent(SceneRoot);

  FrontSamplesComponent = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("FrontSamples"));
  FrontSamplesComponent->SetupAttachment(SceneRoot);
  FrontSamplesComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  FrontSamplesComponent->SetMobility(EComponentMobility::Movable);

  static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
  if (SphereMesh.Succeeded()) {
    FrontSamplesComponent->SetStaticMesh(SphereMesh.Object);
  }
}

void AWildfireRenderActor::Tick(float DeltaSeconds) {
  Super::Tick(DeltaSeconds);
  static_cast<void>(DeltaSeconds);

  UGameInstance* GameInstance = GetGameInstance();
  if (GameInstance == nullptr) {
    return;
  }

  UWildfireClientSubsystem* ClientSubsystem = GameInstance->GetSubsystem<UWildfireClientSubsystem>();
  if (ClientSubsystem == nullptr) {
    return;
  }

  WildfireUEClient::FWildfireFrame Frame;
  if (!ClientSubsystem->GetLatestFrame(Frame) || Frame.Revision == LastRenderedRevision) {
    return;
  }

  const UWildfireClientSettings* Settings = GetDefault<UWildfireClientSettings>();
  const double WorldToCentimeters = Settings != nullptr ? Settings->WorldToCentimeters : 100.0;
  const double SphereRadiusCm = Settings != nullptr ? Settings->FrontSampleSphereRadiusCm : 250.0;
  const int32 MaxRenderedSamples = Settings != nullptr ? Settings->MaxRenderedFrontSamples : 1024;
  const float SphereScale = static_cast<float>(SphereRadiusCm / 50.0);

  FrontSamplesComponent->ClearInstances();
  const int32 SampleCount = FMath::Min(Frame.FrontSamples.Num(), MaxRenderedSamples);
  for (int32 Index = 0; Index < SampleCount; ++Index) {
    const WildfireUEClient::FWildfireFrontSample& Sample = Frame.FrontSamples[Index];
    // This is schematic rendering: XY is world meters in UE centimeters, and Z is a visibility cue from ROS.
    const FVector LocationCm(
      Sample.WorldPositionM.X * WorldToCentimeters,
      Sample.WorldPositionM.Y * WorldToCentimeters,
      FMath::Clamp(Sample.RosMps * 50.0, 0.0, 500.0)
    );
    FrontSamplesComponent->AddInstance(FTransform(FRotator::ZeroRotator, LocationCm, FVector(SphereScale)));
  }

  LastRenderedRevision = Frame.Revision;
  if (!bLoggedFirstRenderUpdate) {
    bLoggedFirstRenderUpdate = true;
    UE_LOG(
      LogWildfireUEClient,
      Log,
      TEXT("Wildfire render update revision=%llu front_samples=%d sim_time_s=%.3f"),
      Frame.Revision,
      Frame.FrontSamples.Num(),
      Frame.SimTimeSeconds
    );
  }

  ClientSubsystem->NotifyRenderUpdate(Frame.Revision);
}
