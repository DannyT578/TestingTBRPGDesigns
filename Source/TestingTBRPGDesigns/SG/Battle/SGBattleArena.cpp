#include "SG/Battle/SGBattleArena.h"

#include "Camera/CameraComponent.h"
#include "Components/ArrowComponent.h"
#include "SG/Data/SGBattleFormation.h"

namespace
{
	// Default layout relative to the arena origin (placed at the centre of a room, on the floor).
	// These are only STARTING positions for a new arena; designers drag the arrows per room.
	const FVector DefaultHeroOffset(-450.0, 0.0, 0.0);
	const FVector DefaultEnemyOffsets[USGBattleFormation::MaxRegularEnemies] =
	{
		{ 300.0,    0.0, 0.0 }, { 200.0, -300.0, 0.0 }, { 200.0,  300.0, 0.0 }, { 400.0, -550.0, 0.0 },
		{ 400.0,  550.0, 0.0 }, { 550.0, -250.0, 0.0 }, { 550.0,  250.0, 0.0 }, { 100.0, -600.0, 0.0 },
	};
	const FVector DefaultBossOffset(600.0, 0.0, 0.0);
	// Behind and to the side of the hero, below a 400 cm ceiling, looking at the enemy line.
	const FVector DefaultCameraOffset(-750.0, 600.0, 330.0);
	const FRotator DefaultCameraRotation(-12.0, -34.0, 0.0);

	const FColor HeroColor(80, 200, 255);
	const FColor EnemyColor(255, 90, 60);
	const FColor BossColor(255, 0, 200);
}

ASGBattleArena::ASGBattleArena()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	auto MakeSpot = [this](const TCHAR* Name, const FVector& Offset, const FColor& Color, float Yaw)
	{
		UArrowComponent* Arrow = CreateDefaultSubobject<UArrowComponent>(Name);
		Arrow->SetupAttachment(Root);
		Arrow->SetRelativeLocationAndRotation(Offset, FRotator(0.0, Yaw, 0.0));
		Arrow->ArrowColor = Color;
		Arrow->ArrowSize = 1.5f;
		Arrow->bIsScreenSizeScaled = false;
		// Arrows are editor markers only; hidden in game by default.
		return Arrow;
	};

	// Hero faces +X (the enemies), enemies face -X (the hero).
	HeroSpot = MakeSpot(TEXT("HeroSpot"), DefaultHeroOffset, HeroColor, 0.0f);
	for (int32 Index = 0; Index < USGBattleFormation::MaxRegularEnemies; ++Index)
	{
		const FName Name(*FString::Printf(TEXT("EnemySpot_%d"), Index));
		EnemySpots.Add(MakeSpot(*Name.ToString(), DefaultEnemyOffsets[Index], EnemyColor, 180.0f));
	}
	BossSpot = MakeSpot(TEXT("BossSpot"), DefaultBossOffset, BossColor, 180.0f);

	BattleCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("BattleCamera"));
	BattleCamera->SetupAttachment(Root);
	BattleCamera->SetRelativeLocationAndRotation(DefaultCameraOffset, DefaultCameraRotation);
}

FTransform ASGBattleArena::GetHeroSpot() const
{
	return HeroSpot->GetComponentTransform();
}

bool ASGBattleArena::GetEnemySpot(int32 ArenaSlot, FTransform& OutSpot) const
{
	if (!EnemySpots.IsValidIndex(ArenaSlot) || !EnemySpots[ArenaSlot])
	{
		return false;
	}
	OutSpot = EnemySpots[ArenaSlot]->GetComponentTransform();
	return true;
}

FTransform ASGBattleArena::GetBossSpot() const
{
	return BossSpot->GetComponentTransform();
}
