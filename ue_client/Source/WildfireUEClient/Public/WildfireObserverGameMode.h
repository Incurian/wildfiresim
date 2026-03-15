#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"

#include "WildfireObserverGameMode.generated.h"

UCLASS()
class WILDFIREUECLIENT_API AWildfireObserverGameMode : public AGameModeBase {
  GENERATED_BODY()

 public:
  AWildfireObserverGameMode();

  virtual void BeginPlay() override;
};
