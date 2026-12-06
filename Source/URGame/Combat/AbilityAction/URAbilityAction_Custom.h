// Written by EXPx2

#pragma once

#include "CoreMinimal.h"
#include "URAbilityActionBase.h"

#include "URAbilityAction_Custom.generated.h"

UCLASS(meta=(DisplayName="Custom"))
class URGAME_API UURAbilityActionCustom : public UURAbilityAction
{
	GENERATED_BODY()
	
public:
	virtual bool HasValidData_Implementation() const override;
	
	virtual FURAbilityActionStartResult TryStartAbilityAction_Implementation(class UURGameplayAbility_ActiveAbility* Ability, FURAbilityActionContext& InContext, const float TimelineElapsed) const override;
};