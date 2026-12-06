// Written by EXPx2

#pragma once

#include "CoreMinimal.h"
#include "URAbilityActionBase.h"
#include "Combat/URHitEffect.h"

#include "URAbilityAction_GiveEffectToSelf.generated.h"

UCLASS(meta=(DisplayName="Give Effect To Self"))
class URGAME_API UURAbilityActionGiveEffectToSelf : public UURAbilityAction
{
	GENERATED_BODY()
	
public:
	virtual bool HasValidData_Implementation() const override;
	
	virtual FURAbilityActionStartResult TryStartAbilityAction_Implementation(class UURGameplayAbility_ActiveAbility* Ability, FURAbilityActionContext& InContext, const float TimelineElapsed) const override;
	
protected:
	/** 부여할 이펙트 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="UR")
	TArray<FURHitEffect> HitEffects;
};