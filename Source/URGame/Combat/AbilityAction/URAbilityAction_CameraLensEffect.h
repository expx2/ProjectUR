// Written by EXPx2

#pragma once

#include "CoreMinimal.h"
#include "URAbilityActionBase.h"

#include "URAbilityAction_CameraLensEffect.generated.h"

UCLASS(meta=(DisplayName="Camera Lens Effect"))
class URGAME_API UURAbilityActionCameraLensEffect : public UURAbilityAction
{
	GENERATED_BODY()
	
public:
	virtual bool HasValidData_Implementation() const override;
	
	virtual FURAbilityActionStartResult TryStartAbilityAction_Implementation(class UURGameplayAbility_ActiveAbility* Ability, FURAbilityActionContext& InContext, const float TimelineElapsed) const override;
	
protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="UR")
	TSubclassOf<class AEmitterCameraLensEffectBase> EffectClass;
};