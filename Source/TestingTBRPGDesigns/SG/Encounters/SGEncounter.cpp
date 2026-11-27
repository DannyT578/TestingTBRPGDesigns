#include "SG/Encounters/SGEncounter.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "SG/Battle/SGBattleSubsystem.h"
#include "SG/Characters/SGHeroCharacter.h"
#include "SG/Core/SGLog.h"
#include "SG/Data/SGEnemyDefinition.h"

ASGEncounter::ASGEncounter()
{
	PrimaryActorTick.bCanEverTick = false;

	// Starting size only; adjust per encounter on the component in the Details panel.
	TouchTrigger = CreateDefaultSubobject<UCapsuleComponent>(TEXT("TouchTrigger"));
	TouchTrigger->InitCapsuleSize(120.0f, 110.0f);
	// Overlap (not block) everything that moves: the hero walks INTO the trigger and the
	// overlap event is the "touch". Pawns generate overlap events by default.
	TouchTrigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	TouchTrigger->SetGenerateOverlapEvents(true);
	RootComponent = TouchTrigger;

	Mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(TouchTrigger);
	// The mesh is visual only; the trigger handles all contact.
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
}

void ASGEncounter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (FreeRoamAppearance)
	{
		FreeRoamAppearance->ApplyToMesh(Mesh);
	}
}

void ASGEncounter::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	if (bDefeated)
	{
		return;
	}

	// Only the player's hero starts battles (not other enemies or physics props).
	const ASGHeroCharacter* Hero = Cast<ASGHeroCharacter>(OtherActor);
	APlayerController* Player = Hero ? Cast<APlayerController>(Hero->GetController()) : nullptr;
	if (!Player)
	{
		return;
	}

	if (USGBattleSubsystem* Battle = GetWorld()->GetSubsystem<USGBattleSubsystem>())
	{
		Battle->StartBattle(this, Player);
	}
}

void ASGEncounter::MarkDefeated()
{
	bDefeated = true;
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	UE_LOG(LogSG, Log, TEXT("Encounter %s defeated."), *GetName());
	OnDefeated.Broadcast(this);
}
