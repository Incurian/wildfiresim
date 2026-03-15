#include "WildfireObserverGameMode.h"

#include "WildfireObserverPawn.h"
#include "WildfireRenderActor.h"

AWildfireObserverGameMode::AWildfireObserverGameMode() {
  DefaultPawnClass = AWildfireObserverPawn::StaticClass();
}

void AWildfireObserverGameMode::BeginPlay() {
  Super::BeginPlay();

  if (GetWorld() != nullptr) {
    GetWorld()->SpawnActor<AWildfireRenderActor>();
  }
}
