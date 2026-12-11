
// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MyAssets/Characters/Enemy/CPP_Enemy_Master.h"
#include "CPP_EnemyActionsInterface.h"
#include "TimerManager.h"
#include "CPP_Enemy_Boss.generated.h"

class ACPP_PlayerChar;
class ACPP_Enemy_Plush;
class UCPP_BossHealthBar;
class UStaticMeshComponent;
class UBoxComponent;
class ACPP_BossActivationVolume;
class USoundBase;
class UNiagaraSystem;
class UNiagaraComponent;

/**
 *
 */
UCLASS()
class THESHADOWWITHIN_API ACPP_Enemy_Boss : public ACPP_Enemy_Master
{
	GENERATED_BODY()

public:

	ACPP_Enemy_Boss();

	// *******************************************************************************
	//                                   SOUNDS
	// *******************************************************************************

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sounds")
	USoundBase* Sound_HasBeenHurt = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sounds")
	USoundBase* Sound_HasBeenDefeated = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sounds")
	USoundBase* Sound_MeleeAttack = nullptr;

	// Sound played when a bear is summoned
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sounds")
	USoundBase* Sound_Summoning = nullptr;

	// *******************************************************************************
	//                                   PARTICLES
	// *******************************************************************************

	// Particles played once at the enemy spawn location
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Particles")
	UNiagaraSystem* Particles_Summoning = nullptr;

	// Particles that continuously play while the boss is summoning
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Particles")
	UNiagaraComponent* Particles_WhileSummoning;

protected:

	virtual void BeginPlay() override;

	// *******************************************************************************
	//                                   COMPONENTS
	// *******************************************************************************

	// Static mesh that marks the location on where the enemies spawn
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components",
		meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* EnemySpawn;

	// Attack Collider
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components",
		meta = (AllowPrivateAccess = "true"))
	UBoxComponent* AttackCollider;

	UFUNCTION()
	void OnBeginAttackOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	UFUNCTION()
	void OnEndAttackOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex
	);

	// *******************************************************************************
	//                                   UI
	// *******************************************************************************

	// UI connection
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UCPP_BossHealthBar> HealthBarWidgetClass;

	UPROPERTY()
	UCPP_BossHealthBar* HealthBarWidgetInstance = nullptr;

	// *******************************************************************************
	//                                   ATTACK
	// *******************************************************************************

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Attack")
	float attackHitBox = 300.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Attack")
	float knockback = 200.f;

	// Is the boss currently attacking?
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Attack")
	bool bEnemyIsAttacking = false;

	void AttackPlayer_Implementation() override;

	void StopAttack();

	// *******************************************************************************
	//                                   HURT
	// *******************************************************************************

	// Is the boss currently hurt?
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Hurt")
	bool bEnemyIsHurt = false;

	// How long does the hurt animation last?
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Hurt",
		meta = (ClampMin = "0.01"))
	float HurtAnimationDuration = 0.5f;

	// Timer used to reset the hurt state
	FTimerHandle HurtAnimationTimer;

	// *******************************************************************************
	//                                   SUMMONING
	// *******************************************************************************

	// Array containing references to the enemies placed in the world
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Spawn")
	TArray<ACPP_Enemy_Plush*> enemy;

	// Is the boss currently summoning enemies?
	// ?: Used by the animation blueprint
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Spawn")
	bool bEnemyIsSummoning = false;

	// How long should the boss remain in the summoning animation?
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Spawn",
		meta = (ClampMin = "0.01"))
	float SummoningAnimationDuration = 1.5f;

	// Timer used to automatically stop the summoning animation
	// ?: Resets whenever another enemy is summoned
	FTimerHandle SummoningAnimationTimer;

	// Scale of the particles played when summoning enemies
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Spawn")
	FVector SummoningParticlesScale = FVector(1.f, 1.f, 1.f);

	// Volume of the summoning sound
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Spawn",
		meta = (ClampMin = "0.0"))
	float SummoningSoundVolume = 1.f;

	void CanBossSpawnEnemies_Implementation(int defeatedAlly) override;

	int remainingSpwnEnemy = 0;

	void HasSpawnLimitReached_Implementation(int summonuedAlly) override;

	// How many enemies have been summoned?
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Spawn")
	int enemyLimit = 0;

	// Checks whether the boss should stop summoning
	void UpdateSummoningState();

	// *******************************************************************************
	//                                   ENEMY DEFEAT
	// *******************************************************************************

	// Has the boss been defeated?
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy|Death")
	bool bHasBeenDefeated = false;

	void DefeatEnemy_Implementation() override;

	// *******************************************************************************
	//                                   PLAYER REFERENCE
	// *******************************************************************************

	// Player Char. reference
	UPROPERTY()
	ACPP_PlayerChar* PlayerCharRef = nullptr;

	// *******************************************************************************
	//                                   BOSS ACTIVATION
	// *******************************************************************************

	// Has the boss fight started?
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Boss Activation")
	bool bBossFightActivated = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss Activation")
	ACPP_BossActivationVolume* activationVolume = nullptr;

	//~~~Final shard to appear when the boss is defeated
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shard")
	AActor* FinalShard;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* FinalShardSpawn;

	
	UFUNCTION(BlueprintCallable, Category = "Boss")
	void ActivateBoss();

public:

	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// *******************************************************************************
	//                                   SETTERS AND GETTERS
	// *******************************************************************************

	ACPP_Enemy_Plush* GetSummonedEnemy(int index);

	int GetSummonedEnemyNum();

	FVector GetSpawnLocation();

	// *******************************************************************************
	//                                   ANIMATION STATES
	// *******************************************************************************

	// Returns whether the boss is currently hurt
	UFUNCTION(BlueprintPure, Category = "Enemy|Animation")
	bool IsHurt() const
	{
		return bEnemyIsHurt;
	}

	// Returns whether the boss has been defeated
	UFUNCTION(BlueprintPure, Category = "Enemy|Animation")
	bool IsDead() const
	{
		return bHasBeenDefeated;
	}

	// Returns whether the boss is currently attacking
	UFUNCTION(BlueprintPure, Category = "Enemy|Animation")
	bool IsAttacking() const
	{
		return bEnemyIsAttacking;
	}

	// Returns whether the boss is currently summoning enemies
	UFUNCTION(BlueprintPure, Category = "Enemy|Animation")
	bool IsSummoning() const
	{
		return bEnemyIsSummoning;
	}

	// Resets the hurt animation
	UFUNCTION(BlueprintCallable, Category = "Enemy|Animation")
	void FinishHurtAnimation();

	// Resets the attack animation
	UFUNCTION(BlueprintCallable, Category = "Enemy|Animation")
	void FinishAttackAnimation();

	// Hides the boss after its death animation has finished
	UFUNCTION(BlueprintCallable, Category = "Enemy|Animation")
	void FinishDeathAnimation();

	// *******************************************************************************
	//                                   SUMMONING FUNCTIONS
	// *******************************************************************************

	// Starts the summoning animation and resets its timer
	UFUNCTION(BlueprintCallable, Category = "Enemy|Spawn")
	void StartSummoning();

	// Stops the summoning animation and continuous particles
	UFUNCTION(BlueprintCallable, Category = "Enemy|Spawn")
	void FinishSummoning();

	// *******************************************************************************
	//                                   SUMMONING EFFECTS
	// *******************************************************************************

	// Plays the sound and particles at the enemy spawn location
	// ?: Called whenever the boss summons an enemy
	UFUNCTION(BlueprintCallable, Category = "Enemy|Spawn")
	void PlaySummoningEffects();

};
