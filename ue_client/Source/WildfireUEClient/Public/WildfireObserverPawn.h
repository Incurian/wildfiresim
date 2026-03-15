#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SpectatorPawn.h"

#include "WildfireObserverPawn.generated.h"

class UWildfireClientSubsystem;

UCLASS()
class WILDFIREUECLIENT_API AWildfireObserverPawn : public ASpectatorPawn {
  GENERATED_BODY()

 public:
  AWildfireObserverPawn();

 protected:
  virtual void BeginPlay() override;
  virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

 private:
  UWildfireClientSubsystem* GetClientSubsystem() const;
  FVector2D ProjectAheadMeters(double DistanceM) const;
  void SubmitIgniteAhead();
  void SubmitDozerAhead();
  void SendPing();
};
