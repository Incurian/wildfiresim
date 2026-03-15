#include "WildfireObserverPawn.h"

#include "Components/InputComponent.h"
#include "InputCoreTypes.h"
#include "WildfireClientSettings.h"
#include "WildfireClientSubsystem.h"
#include "WildfireUEClient.h"

AWildfireObserverPawn::AWildfireObserverPawn() {
  bAddDefaultMovementBindings = true;
}

void AWildfireObserverPawn::BeginPlay() {
  Super::BeginPlay();
  SetActorLocation(FVector(0.0, 0.0, 8000.0));
}

void AWildfireObserverPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) {
  Super::SetupPlayerInputComponent(PlayerInputComponent);

  if (PlayerInputComponent == nullptr) {
    return;
  }

  PlayerInputComponent->BindKey(EKeys::I, IE_Pressed, this, &AWildfireObserverPawn::SubmitIgniteAhead);
  PlayerInputComponent->BindKey(EKeys::O, IE_Pressed, this, &AWildfireObserverPawn::SubmitDozerAhead);
  PlayerInputComponent->BindKey(EKeys::P, IE_Pressed, this, &AWildfireObserverPawn::SendPing);
}

UWildfireClientSubsystem* AWildfireObserverPawn::GetClientSubsystem() const {
  UGameInstance* GameInstance = GetGameInstance();
  return GameInstance != nullptr ? GameInstance->GetSubsystem<UWildfireClientSubsystem>() : nullptr;
}

FVector2D AWildfireObserverPawn::ProjectAheadMeters(const double DistanceM) const {
  const UWildfireClientSettings* Settings = GetDefault<UWildfireClientSettings>();
  const double WorldToCentimeters = Settings != nullptr ? Settings->WorldToCentimeters : 100.0;
  const FVector PointCm = GetActorLocation() + GetActorForwardVector() * (DistanceM * WorldToCentimeters);
  return FVector2D(PointCm.X / WorldToCentimeters, PointCm.Y / WorldToCentimeters);
}

void AWildfireObserverPawn::SubmitIgniteAhead() {
  UWildfireClientSubsystem* ClientSubsystem = GetClientSubsystem();
  const UWildfireClientSettings* Settings = GetDefault<UWildfireClientSettings>();
  if (ClientSubsystem == nullptr || Settings == nullptr) {
    return;
  }

  const FVector2D CenterM = ProjectAheadMeters(Settings->CommandDistanceM);
  if (!ClientSubsystem->SendIgnitePointCommand(CenterM, 20.0, TEXT("observer-ignite"))) {
    UE_LOG(LogWildfireUEClient, Error, TEXT("Wildfire observer ignite failed: %s"), *ClientSubsystem->GetLastError());
  }
}

void AWildfireObserverPawn::SubmitDozerAhead() {
  UWildfireClientSubsystem* ClientSubsystem = GetClientSubsystem();
  const UWildfireClientSettings* Settings = GetDefault<UWildfireClientSettings>();
  if (ClientSubsystem == nullptr || Settings == nullptr) {
    return;
  }

  const double WorldToCentimeters = Settings->WorldToCentimeters;
  const FVector CenterCm = GetActorLocation() + GetActorForwardVector() * (Settings->CommandDistanceM * WorldToCentimeters);
  const FVector RightCm = GetActorRightVector();
  const FVector StartCm = CenterCm - RightCm * (0.5 * Settings->DozerLineLengthM * WorldToCentimeters);
  const FVector EndCm = CenterCm + RightCm * (0.5 * Settings->DozerLineLengthM * WorldToCentimeters);
  const FVector2D StartM(StartCm.X / WorldToCentimeters, StartCm.Y / WorldToCentimeters);
  const FVector2D EndM(EndCm.X / WorldToCentimeters, EndCm.Y / WorldToCentimeters);
  if (!ClientSubsystem->SendDozerLineCommand(StartM, EndM, Settings->DozerLineWidthM, TEXT("observer-dozer"))) {
    UE_LOG(LogWildfireUEClient, Error, TEXT("Wildfire observer dozer failed: %s"), *ClientSubsystem->GetLastError());
  }
}

void AWildfireObserverPawn::SendPing() {
  UWildfireClientSubsystem* ClientSubsystem = GetClientSubsystem();
  if (ClientSubsystem == nullptr) {
    return;
  }

  if (!ClientSubsystem->SendPing()) {
    UE_LOG(LogWildfireUEClient, Error, TEXT("Wildfire observer ping failed: %s"), *ClientSubsystem->GetLastError());
  }
}
