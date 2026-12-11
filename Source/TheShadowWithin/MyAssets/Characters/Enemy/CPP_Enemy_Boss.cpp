
// Fill out your copyright notice in the Description page of Project Settings.

#include "MyAssets/Characters/Enemy/CPP_Enemy_Boss.h"
#include "PaperZDCharacter.h"
#include "Kismet/GameplayStatics.h" // Required for getting the player character
#include "MyAssets/Characters/CPP_PlayerChar.h" // Required for player char. casting
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SphereComponent.h"
#include "Components/BoxComponent.h"
#include "PaperTileMapActor.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "MyAssets/Characters/Enemy/CPP_EnemyAiController.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISense_Sight.h"
#include "PaperFlipbookComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Blueprint/UserWidget.h"
#include "MyAssets/UI/CPP_BossHealthBar.h"
#include "Components/StaticMeshComponent.h"
#include "MyAssets/Characters/Enemy/CPP_Enemy_Plush.h"
#include "MyAssets/Actors/CPP_BossActivationVolume.h"
#include "NiagaraSystem.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

// *******************************************************************************
//                                   CONSTRUCTOR
// *******************************************************************************

ACPP_Enemy_Boss::ACPP_Enemy_Boss()
{
	AttackCollider = CreateDefaultSubobject<UBoxComponent>(
		TEXT("Attack Collider")
	);

	AttackCollider->SetupAttachment(GetSprite());

	AttackCollider->OnComponentBeginOverlap.AddDynamic(
		this,
		&ACPP_Enemy_Boss::OnBeginAttackOverlap
	);

	AttackCollider->OnComponentEndOverlap.AddDynamic(
		this,
		&ACPP_Enemy_Boss::OnEndAttackOverlap
	);

	EnemySpawn = CreateDefaultSubobject<UStaticMeshComponent>(
		TEXT("Spawnpoint")
	);

	EnemySpawn->SetupAttachment(GetSprite());

	FinalShardSpawn = CreateDefaultSubobject<UStaticMeshComponent>("Final Shard Spawn");
	FinalShardSpawn->SetupAttachment(GetSprite());
	
	// Particles that play while the boss is summoning
	Particles_WhileSummoning = CreateDefaultSubobject<UNiagaraComponent>(
		TEXT("While Summoning Particles")
	);

	Particles_WhileSummoning->SetupAttachment(GetSprite());

	// These particles should not play until the boss starts summoning
	Particles_WhileSummoning->SetAutoActivate(false);

	PrimaryActorTick.bCanEverTick = true;
}

// *******************************************************************************
//                                   BEGIN PLAY
// *******************************************************************************

void ACPP_Enemy_Boss::BeginPlay()
{
	Super::BeginPlay();

	// Get the reference to the player's character
	PlayerCharRef = Cast<ACPP_PlayerChar>(
		UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)
	);

	//~~~assigns the max number of spawnable enemies the boss can spawn for when the enemies are defeated the boss can summon them again
	if (!enemy.IsEmpty()) {
		remainingSpwnEnemy = enemy.Num() - 1;
	}

	// Make sure an activation volume was assigned
	if (IsValid(activationVolume))
	{
		activationVolume->OnBossArenaReached.AddDynamic(
			this,
			&ACPP_Enemy_Boss::ActivateBoss
		);
	}

	// Make sure the summoning particles are initially disabled
	if (Particles_WhileSummoning)
	{
		Particles_WhileSummoning->DeactivateImmediate();
	}
}

// *******************************************************************************
//                                   TICK
// *******************************************************************************

void ACPP_Enemy_Boss::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Safety Check
	if (!IsValid(PlayerCharRef)) return;
}

// *******************************************************************************
//                                   ATTACK OVERLAP
// *******************************************************************************

void ACPP_Enemy_Boss::OnBeginAttackOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult
)
{
	// Make sure the boss has not been defeated
	if (bHasBeenDefeated) return;

	ACPP_PlayerChar* player = Cast<ACPP_PlayerChar>(OtherActor);

	if (player)
	{
		// The player is within attacking distance
		// ?: This does not mean that the boss is currently attacking

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1,
				2.0f,
				FColor::White,
				TEXT("Player is within attacking distance")
			);
		}

		if (ACPP_EnemyAiController* enemyController =
			Cast<ACPP_EnemyAiController>(GetController()))
		{
			if (enemyController->GetBlackboardComponent())
			{
				enemyController->GetBlackboardComponent()->SetValueAsBool(
					"CanAttackPlayer",
					true
				);
			}
		}
	}
}

void ACPP_Enemy_Boss::OnEndAttackOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex
)
{
	ACPP_PlayerChar* player = Cast<ACPP_PlayerChar>(OtherActor);

	if (player)
	{
		StopAttack();

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1,
				2.0f,
				FColor::White,
				TEXT("Stop")
			);
		}
	}
}

// *******************************************************************************
//                                   ATTACK PLAYER
// *******************************************************************************

void ACPP_Enemy_Boss::AttackPlayer_Implementation()
{
	// Make sure the boss can attack
	if (bHasBeenDefeated || bEnemyIsHurt || bEnemyIsSummoning)
	{
		bEnemyIsAttacking = false;
		return;
	}

	// Start the attack animation
	// ?: The animation notify will reset this boolean
	bEnemyIsAttacking = true;

	FHitResult hit;

	FVector start = GetActorLocation();
	FVector end = GetActorLocation();

	FQuat rot = FQuat::Identity;

	FCollisionShape box = FCollisionShape::MakeBox(
		FVector(0, 50.f, 2000.f)
	);

	FCollisionQueryParams traceParams;
	traceParams.AddIgnoredActor(this);

	FCollisionObjectQueryParams objectType;

	// Adds a specific object type to search, in this case it will be the pawn object type
	objectType.AddObjectTypesToQuery(ECC_Pawn);

	float knockbackDirection;

	// Checks the orientation of the sprite to determine the correct direction the attack should face
	if (GetSprite()->GetRelativeRotation().Yaw < 0)
	{
		// Facing RIGHT
		end.X = GetActorLocation().X + attackHitBox;
		knockbackDirection = knockback;
	}
	else
	{
		// Facing LEFT
		end.X = GetActorLocation().X + (-attackHitBox);
		knockbackDirection = -(knockback);
	}

	if (GetWorld()->SweepSingleByObjectType(
		hit,
		start,
		end,
		rot,
		objectType,
		box,
		traceParams
	))
	{
		ACPP_PlayerChar* player = Cast<ACPP_PlayerChar>(hit.GetActor());

		if (player)
		{
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(
					-1,
					2.0f,
					FColor::White,
					TEXT("Attacking Player")
				);
			}

			

			// Check if the player is defending
			if (!player->GetIsPlayerDefending())
			{
				player->LaunchCharacter(
					FVector(knockbackDirection, 0, 0),
					true,
					false
				);
				player->Hurt();
			}
		}
	}

	// Melee Attack sound
	if (Sound_MeleeAttack)
	{
		UGameplayStatics::PlaySoundAtLocation(
			GetWorld(),
			Sound_MeleeAttack,
			GetActorLocation(),
			1.f, // Volume
			FMath::FRandRange(0.8f, 1.2f) // Random Pitch
		);
	}
}

// *******************************************************************************
//                                   STOP ATTACK
// *******************************************************************************

void ACPP_Enemy_Boss::StopAttack()
{
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			-1,
			2.0f,
			FColor::White,
			TEXT("Attack has stopped")
		);
	}

	if (ACPP_EnemyAiController* enemyController =
		Cast<ACPP_EnemyAiController>(GetController()))
	{
		if (enemyController->GetBlackboardComponent())
		{
			enemyController->GetBlackboardComponent()->SetValueAsBool(
				"CanAttackPlayer",
				false
			);
		}
	}
}

// *******************************************************************************
//                                   FINISH ATTACK ANIMATION
// *******************************************************************************

void ACPP_Enemy_Boss::FinishAttackAnimation()
{
	// Finish the attack animation
	bEnemyIsAttacking = false;
}

// *******************************************************************************
//                                   DEFEAT ENEMY
// *******************************************************************************

void ACPP_Enemy_Boss::DefeatEnemy_Implementation()
{
	// Make sure the boss has not already been defeated
	if (bHasBeenDefeated) return;

	// Check if the boss has received its final hit
	if (enemyHP <= 1)
	{
		enemyHP = 0;

		// Update the animation states
		bHasBeenDefeated = true;
		//HealthBarWidgetInstance->SetBossHealthBar(0);

		//~~~When the boss is defeated the final shard will appear to end the game
		if (FinalShard) {
			FinalShard->SetActorLocation(FinalShardSpawn->GetComponentLocation());
		}
		bEnemyIsHurt = false;
		bEnemyIsAttacking = false;

		// Stop the hurt animation timer
		GetWorldTimerManager().ClearTimer(HurtAnimationTimer);

		// Stop the summoning animation, particles and timer
		FinishSummoning();

		// Disable the boss's collisions
		GetCapsuleComponent()->SetCollisionEnabled(
			ECollisionEnabled::NoCollision
		);

		AttackCollider->SetCollisionEnabled(
			ECollisionEnabled::NoCollision
		);

		// Disable the boss's AI
		if (ACPP_EnemyAiController* enemyController =
			Cast<ACPP_EnemyAiController>(GetController()))
		{
			if (enemyController->GetAIPerceptionComponent())
			{
				enemyController->GetAIPerceptionComponent()->SetSenseEnabled(
					UAISense_Sight::StaticClass(),
					false
				);
			}

			if (enemyController->GetBlackboardComponent())
			{
				enemyController->GetBlackboardComponent()->SetValueAsBool(
					"IsDead",
					true
				);

				enemyController->GetBlackboardComponent()->SetValueAsBool(
					"CanAttackPlayer",
					false
				);
			}

			enemyController->StopMovement();
		}

		// Stop the boss's movement
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();

		// Play the death sound
		if (Sound_HasBeenDefeated)
		{
			UGameplayStatics::PlaySoundAtLocation(
				GetWorld(),
				Sound_HasBeenDefeated,
				GetActorLocation(),
				1.f
			);
		}

		// Update the boss's health bar
		if (IsValid(HealthBarWidgetInstance))
		{
			HealthBarWidgetInstance->SetBossHealthBar(0);
		}

		// Do not hide the sprite yet
		// ?: The death animation needs to finish playing first
	}
	else
	{
		// Decrease the boss's health
		enemyHP -= 1;

		// Start the hurt animation
		bEnemyIsHurt = true;

		// Interrupt the attack animation
		bEnemyIsAttacking = false;

		// Play the hurt sound
		if (Sound_HasBeenHurt)
		{
			UGameplayStatics::PlaySoundAtLocation(
				GetWorld(),
				Sound_HasBeenHurt,
				GetActorLocation(),
				1.f,
				FMath::FRandRange(0.9f, 1.1f)
			);
		}

		// Reset the previous hurt animation timer
		GetWorldTimerManager().ClearTimer(HurtAnimationTimer);

		// Finish the hurt animation after the specified duration
		GetWorldTimerManager().SetTimer(
			HurtAnimationTimer,
			this,
			&ACPP_Enemy_Boss::FinishHurtAnimation,
			FMath::Max(0.01f, HurtAnimationDuration),
			false
		);

		// Update the boss's health bar
		if (IsValid(HealthBarWidgetInstance))
		{
			HealthBarWidgetInstance->SetBossHealthBar(enemyHP);
		}
	}
}

// *******************************************************************************
//                                   FINISH HURT ANIMATION
// *******************************************************************************

void ACPP_Enemy_Boss::FinishHurtAnimation()
{
	// Finish the hurt animation
	bEnemyIsHurt = false;

	// Clear the hurt animation timer
	GetWorldTimerManager().ClearTimer(HurtAnimationTimer);
}

// *******************************************************************************
//                                   FINISH DEATH ANIMATION
// *******************************************************************************

void ACPP_Enemy_Boss::FinishDeathAnimation()
{
	// Make sure the boss has actually been defeated
	if (!bHasBeenDefeated) return;

	// Hide the boss after the death animation has finished
	GetSprite()->SetVisibility(false);
}

// *******************************************************************************
//                                   CAN BOSS SPAWN ENEMIES
// *******************************************************************************

void ACPP_Enemy_Boss::CanBossSpawnEnemies_Implementation(int defeatedAlly)
{
	// Make sure the boss has not been defeated
	if (bHasBeenDefeated) return;

	if (remainingSpwnEnemy <= 1)
	{
		if (ACPP_EnemyAiController* enemyController =
			Cast<ACPP_EnemyAiController>(GetController()))
		{
			if (enemyController->GetBlackboardComponent())
			{
				enemyController->GetBlackboardComponent()->SetValueAsBool(
					"CanSpawnBackUp",
					false
				);
			}
		}

		// Reset the number of summoned enemies
		enemyLimit = 0;

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1,
				5.0f,
				FColor::Green,
				TEXT("Enemies are dead meat")
			);
		}
	}
	else
	{
		remainingSpwnEnemy -= defeatedAlly;

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1,
				20.0f,
				FColor::Green,
				FString::FromInt(remainingSpwnEnemy)
			);
		}
	}

	// Check whether the boss should stop summoning
	UpdateSummoningState();
}

// *******************************************************************************
//                                   HAS SPAWN LIMIT REACHED
// *******************************************************************************

void ACPP_Enemy_Boss::HasSpawnLimitReached_Implementation(int summonuedAlly)
{
	// Make sure the boss fight is active
	if (!bBossFightActivated || bHasBeenDefeated) return;

	// Make sure there are enemies assigned to the array
	if (enemy.IsEmpty()) return;

	// Store the previous amount of summoned enemies
	const int PreviousEnemyLimit = enemyLimit;

	// Increase the number of summoned enemies
	enemyLimit += FMath::Max(0, summonuedAlly);

	// Make sure the counter does not exceed the amount of enemies
	enemyLimit = FMath::Clamp(
		enemyLimit,
		0,
		enemy.Num()
	);

	// Did a new enemy get summoned?
	if (enemyLimit > PreviousEnemyLimit)
	{
		// Start the summoning animation or reset its timer
		StartSummoning();

		// Play the sound and particles at the spawnpoint
		PlaySummoningEffects();
	}

	// Check if the spawn limit has been reached
	if (enemyLimit >= enemy.Num())
	{
		if (ACPP_EnemyAiController* enemyController =
			Cast<ACPP_EnemyAiController>(GetController()))
		{
			if (enemyController->GetBlackboardComponent())
			{
				enemyController->GetBlackboardComponent()->SetValueAsBool(
					"CanSpawnBackUp",
					true
				);
			}
		}

		remainingSpwnEnemy = enemy.Num();

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1,
				10.0f,
				FColor::Green,
				TEXT("Spawn Limit has been reached")
			);
		}
	}

	// Update the summoning animation state
	UpdateSummoningState();

	// Debugging: Display how many enemies have been summoned
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			-1,
			3.0f,
			FColor::Cyan,
			FString::Printf(
				TEXT("Summoned Enemies: %d / %d"),
				enemyLimit,
				enemy.Num()
			)
		);
	}
}

// *******************************************************************************
//                                   ACTIVATE BOSS
// *******************************************************************************

void ACPP_Enemy_Boss::ActivateBoss()
{
	// Prevent activating the boss multiple times
	if (bBossFightActivated || bHasBeenDefeated) return;

	// The boss fight has started
	bBossFightActivated = true;

	if (HealthBarWidgetClass)
	{
		HealthBarWidgetInstance = CreateWidget<UCPP_BossHealthBar>(
			GetWorld(),
			HealthBarWidgetClass
		);

		if (HealthBarWidgetInstance)
		{
			HealthBarWidgetInstance->AddToViewport();

			HealthBarWidgetInstance->SetBossHealthBarMax(
				enemyHP
			);
		}
	}

	if (ACPP_EnemyAiController* enemyController =
		Cast<ACPP_EnemyAiController>(GetController()))
	{
		if (enemyController->GetBlackboardComponent())
		{
			enemyController->GetBlackboardComponent()->SetValueAsBool(
				"IsBossActivated",
				true
			);
		}
	}

	// Check the summoning state
	UpdateSummoningState();
}

// *******************************************************************************
//                                   GET SUMMONED ENEMY
// *******************************************************************************

ACPP_Enemy_Plush* ACPP_Enemy_Boss::GetSummonedEnemy(int index)
{
	// Check if the index is valid
	if (!enemy.IsValidIndex(index))
	{
		return nullptr;
	}

	return enemy[index];
}

// *******************************************************************************
//                                   GET SUMMONED ENEMY NUM
// *******************************************************************************

int ACPP_Enemy_Boss::GetSummonedEnemyNum()
{
	return enemy.Num();
}

// *******************************************************************************
//                                   GET SPAWN LOCATION
// *******************************************************************************

FVector ACPP_Enemy_Boss::GetSpawnLocation()
{
	return EnemySpawn->GetComponentLocation();
}

// *******************************************************************************
//                                   UPDATE SUMMONING STATE
// *******************************************************************************

void ACPP_Enemy_Boss::UpdateSummoningState()
{
	// Check if the boss should stop summoning
	if (!bBossFightActivated ||
		bHasBeenDefeated ||
		enemy.IsEmpty() ||
		enemyLimit >= enemy.Num())
	{
		FinishSummoning();
	}

	// NOTE: Do not automatically start the summoning animation here.
	// ?: Otherwise, the animation could start even when no enemies
	// are actually being summoned.
}

// *******************************************************************************
//                                   START SUMMONING
// *******************************************************************************

void ACPP_Enemy_Boss::StartSummoning()
{
	// Make sure the boss fight is active and the boss is alive
	if (!bBossFightActivated || bHasBeenDefeated) return;

	// Make sure there are enemies assigned to the array
	if (enemy.IsEmpty()) return;

	// Is the boss starting a new summoning animation?
	if (!bEnemyIsSummoning)
	{
		// Start the summoning animation
		bEnemyIsSummoning = true;

		// Stop the attack animation
		bEnemyIsAttacking = false;

		// Activate the continuous summoning particles
		if (Particles_WhileSummoning)
		{
			Particles_WhileSummoning->Activate(true);
		}

		// Debugging
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1,
				2.0f,
				FColor::Magenta,
				TEXT("Boss has started summoning")
			);
		}
	}

	// Reset the previous summoning timer
	GetWorldTimerManager().ClearTimer(SummoningAnimationTimer);

	// Stop the summoning animation after the specified duration
	// ?: Every time this function is called, the timer restarts
	GetWorldTimerManager().SetTimer(
		SummoningAnimationTimer,
		this,
		&ACPP_Enemy_Boss::FinishSummoning,
		FMath::Max(0.01f, SummoningAnimationDuration),
		false
	);
}

// *******************************************************************************
//                                   FINISH SUMMONING
// *******************************************************************************

void ACPP_Enemy_Boss::FinishSummoning()
{
	// Was the boss previously summoning?
	const bool WasSummoning = bEnemyIsSummoning;

	// Finish the summoning animation
	bEnemyIsSummoning = false;

	// Clear the summoning animation timer
	GetWorldTimerManager().ClearTimer(SummoningAnimationTimer);

	// Stop the continuous summoning particles
	if (Particles_WhileSummoning)
	{
		Particles_WhileSummoning->DeactivateImmediate();
	}

	// Debugging
	if (WasSummoning && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			-1,
			2.0f,
			FColor::Magenta,
			TEXT("Boss has finished summoning")
		);
	}
}

// *******************************************************************************
//                                   PLAY SUMMONING EFFECTS
// *******************************************************************************

void ACPP_Enemy_Boss::PlaySummoningEffects()
{
	// Make sure the boss has not been defeated
	if (bHasBeenDefeated) return;

	// Make sure the enemy spawn component exists
	if (!IsValid(EnemySpawn)) return;

	// Get the location where the enemy will be summoned
	const FVector SpawnLocation = EnemySpawn->GetComponentLocation();

	// Get the rotation of the spawnpoint
	const FRotator SpawnRotation = EnemySpawn->GetComponentRotation();

	// Play the summoning sound
	if (Sound_Summoning)
	{
		UGameplayStatics::PlaySoundAtLocation(
			GetWorld(),
			Sound_Summoning,
			SpawnLocation,
			SummoningSoundVolume,
			FMath::FRandRange(0.9f, 1.1f)
		);
	}

	// Spawn the summoning particles
	if (Particles_Summoning)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			Particles_Summoning,
			SpawnLocation,
			SpawnRotation,
			SummoningParticlesScale,
			true, // Auto Destroy
			true  // Auto Activate
		);
	}
}
