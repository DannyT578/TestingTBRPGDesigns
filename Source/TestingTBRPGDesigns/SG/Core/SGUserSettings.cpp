#include "SG/Core/SGUserSettings.h"

#include "AudioDevice.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "SG/Core/SGLog.h"

#define LOCTEXT_NAMESPACE "SGUserSettings"

namespace
{
	const TCHAR* SlotName = TEXT("SGUserSettings");
}

USGUserSettings* USGUserSettings::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<USGUserSettings>() : nullptr;
}

const FSGUserSettingsData& USGUserSettings::GetData(const UObject* WorldContext)
{
	static const FSGUserSettingsData Defaults;
	const USGUserSettings* Settings = Get(WorldContext);
	return Settings ? Settings->Data : Defaults;
}

void USGUserSettings::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (const USGSettingsSave* Save = Cast<USGSettingsSave>(UGameplayStatics::LoadGameFromSlot(SlotName, 0)))
	{
		Data = Save->Data;
		UE_LOG(LogSG, Log, TEXT("User settings loaded"));
	}
	Apply();
}

void USGUserSettings::SaveAndApply()
{
	USGSettingsSave* Save = Cast<USGSettingsSave>(UGameplayStatics::CreateSaveGameObject(USGSettingsSave::StaticClass()));
	Save->Data = Data;
	UGameplayStatics::SaveGameToSlot(Save, SlotName, 0);
	Apply();
}

void USGUserSettings::ResetToDefaults()
{
	Data = FSGUserSettingsData();
	SaveAndApply();
}

void USGUserSettings::Apply()
{
	// Master volume: the audio device's transient volume scales everything it plays.
	if (const UWorld* World = GetWorld())
	{
		if (FAudioDeviceHandle Device = World->GetAudioDevice())
		{
			Device->SetTransientPrimaryVolume(FMath::Clamp(Data.MasterVolume, 0, 100) / 100.0f);
		}
	}
}

float USGUserSettings::PaceScale(const UObject* WorldContext)
{
	static const float Scales[] = { 1.0f, 0.6f, 0.35f };
	return Scales[FMath::Clamp(GetData(WorldContext).BattleSpeed, 0, 2)];
}

float USGUserSettings::DamageToHeroScale(const UObject* WorldContext)
{
	static const float Scales[] = { 0.6f, 1.0f, 1.35f };
	return Scales[FMath::Clamp(GetData(WorldContext).Difficulty, 0, 2)];
}

float USGUserSettings::DamageToEnemyScale(const UObject* WorldContext)
{
	static const float Scales[] = { 1.25f, 1.0f, 0.9f };
	return Scales[FMath::Clamp(GetData(WorldContext).Difficulty, 0, 2)];
}

float USGUserSettings::AimSpeedScale(const UObject* WorldContext)
{
	return GetData(WorldContext).AimRingSpeed == 0 ? 0.7f : 1.0f;
}

float USGUserSettings::ParryWindowScale(const UObject* WorldContext)
{
	return GetData(WorldContext).bParryAssist ? 1.5f : 1.0f;
}

FText USGUserSettings::DifficultyLabel(int32 Value)
{
	switch (Value)
	{
	case 0:  return LOCTEXT("Story", "Story");
	case 2:  return LOCTEXT("Hard", "Hard");
	default: return LOCTEXT("Normal", "Normal");
	}
}

FText USGUserSettings::BattleSpeedLabel(int32 Value)
{
	switch (Value)
	{
	case 1:  return LOCTEXT("Fast", "Fast");
	case 2:  return LOCTEXT("Fastest", "Fastest");
	default: return LOCTEXT("NormalSpeed", "Normal");
	}
}

#undef LOCTEXT_NAMESPACE
