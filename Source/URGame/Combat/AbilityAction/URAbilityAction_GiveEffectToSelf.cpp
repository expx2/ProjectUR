// Written by EXPx2

#include "URAbilityAction_GiveEffectToSelf.h"

#include "URGame.h"
#include "AbilitySystem/AbilityTask/AbilityActionTask/AbilityActionTask_Custom.h"
#include "AbilitySystem/GameplayAbility/URGameplayAbility_ActiveAbility.h"
#include "BlueprintLibrary/URCombatBlueprintLibrary.h"

bool UURAbilityActionGiveEffectToSelf::HasValidData_Implementation() const
{
	return !HitEffects.IsEmpty();
}

FURAbilityActionStartResult UURAbilityActionGiveEffectToSelf::TryStartAbilityAction_Implementation(
	UURGameplayAbility_ActiveAbility* Ability,
	FURAbilityActionContext& InContext, 
	const float TimelineElapsed) const
{
	if (!HasValidData())
	{
		return FURAbilityActionStartResult::Failed();
	}
	
	if (!Ability->K2_HasAuthority())
	{
		return FURAbilityActionStartResult::Completed();
	}
	
	UAbilitySystemComponent* ASC = Ability->GetAbilitySystemComponentFromActorInfo();
	if (!ASC)
	{
		return FURAbilityActionStartResult::Failed();
	}
	
	const UURGameplayAbility_ActiveAbility* ActiveAbility = Cast<UURGameplayAbility_ActiveAbility>(Ability);
	const FGameplayEffectContextHandle EffectContext = ActiveAbility
														   ? ActiveAbility->MakeHitEffectContext(Ability->GetCurrentAbilitySpecHandle(),Ability->GetCurrentActorInfo())
														   : Ability->MakeEffectContext(Ability->GetCurrentAbilitySpecHandle(),Ability->GetCurrentActorInfo());
	
	const bool bIsSuccess = UURCombatBlueprintLibrary::Hit(
		ASC,
		Ability->GetOwningActorFromActorInfo(), 
		HitEffects, 
		EffectContext);
	
	return bIsSuccess ? FURAbilityActionStartResult::Completed() : FURAbilityActionStartResult::Failed();
}
