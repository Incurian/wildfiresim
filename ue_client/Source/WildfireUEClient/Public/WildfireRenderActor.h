#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "WildfireRenderActor.generated.h"

class UInstancedStaticMeshComponent;
class USceneComponent;

UCLASS()
class WILDFIREUECLIENT_API AWildfireRenderActor : public AActor {
  GENERATED_BODY()

 public:
  AWildfireRenderActor();

  virtual void Tick(float DeltaSeconds) override;

 private:
  UPROPERTY(VisibleAnywhere)
  TObjectPtr<USceneComponent> SceneRoot;

  UPROPERTY(VisibleAnywhere)
  TObjectPtr<UInstancedStaticMeshComponent> FrontSamplesComponent;

  uint64 LastRenderedRevision {};
  bool bLoggedFirstRenderUpdate {false};
};
