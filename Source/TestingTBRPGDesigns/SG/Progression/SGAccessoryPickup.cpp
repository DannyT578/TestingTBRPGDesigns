#include "SG/Progression/SGAccessoryPickup.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "NiagaraComponent.h"
#include "SG/Characters/SGHeroCharacter.h"
#include "SG/Core/SGPlayerController.h"
#include "SG/Progression/SGAccessoryDefinition.h"

#define LOCTEXT_NAMESPACE "SGPickup"

ASGAccessoryPickup::ASGAccessoryPickup()
{
	PrimaryActorTick.bCanEverTick = true;

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->InitSphereRadius(90.0f);
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	SetRootComponent(Trigger);

	Display = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Display"));
	Display->SetupAttachment(Trigger);
	Display->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Display->SetRelativeLocation(FVector(0.0, 0.0, 10.0));

	Glow = CreateDefaultSubobject<UNiagaraComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Trigger);
	Glow->SetRelativeLocation(FVector(0.0, 0.0, -60.0));
}

void ASGAccessoryPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// Show the accessory's own mesh in the editor too, so level design sees what it places.
	Display->SetStaticMesh(Accessory ? Accessory->Mesh.Get() : nullptr);
	Display->SetRelativeScale3D(FVector(DisplayScale));
}

void ASGAccessoryPickup::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ASGAccessoryPickup::HandleOverlap);
}

void ASGAccessoryPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	Display->SetRelativeRotation(FRotator(0.0, Age * SpinDegreesPerSecond, 0.0));
	Display->SetRelativeLocation(FVector(0.0, 0.0, 10.0 + 8.0 * FMath::Sin(Age * 2.0)));
}

void ASGAccessoryPickup::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ASGHeroCharacter* Hero = Cast<ASGHeroCharacter>(OtherActor);
	if (!Hero || !Accessory)
	{
		return;
	}
	// Worn at once if its slot is free; otherwise it goes in the bag (Tab menu > Accessories to swap).
	const bool bWorn = Hero->AddAccessory(Accessory, /*bEquipIfFree*/ true);
	if (ASGPlayerController* Player = Cast<ASGPlayerController>(Hero->GetController()))
	{
		const FText Wearer = Accessory->IsBeastSlot() ? LOCTEXT("Beast", "Rougarou") : LOCTEXT("Hero", "Hero");
		Player->ShowToast(bWorn
			? FText::Format(LOCTEXT("Equipped", "{0} found and equipped ({1})   {2}"), Accessory->DisplayName, Wearer, Accessory->DescribeBonus())
			: FText::Format(LOCTEXT("Bagged", "{0} found ({1})   {2}   -   in your bag: Tab to wear it"), Accessory->DisplayName, Wearer,
				Accessory->DescribeBonus()));
	}
	Destroy();
}

#undef LOCTEXT_NAMESPACE
