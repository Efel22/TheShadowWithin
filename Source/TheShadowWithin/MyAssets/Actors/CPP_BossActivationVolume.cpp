// Fill out your copyright notice in the Description page of Project Settings.


#include "MyAssets/Actors/CPP_BossActivationVolume.h"
#include "Kismet/GameplayStatics.h" // Required for getting the player character
#include "MyAssets/Characters/CPP_PlayerChar.h"
#include "Components/BoxComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "MyAssets/Characters/Enemy/CPP_EnemyAiController.h"
#include "Blueprint/UserWidget.h"
#include "MyAssets/UI/CPP_BossHealthBar.h"
#include "Kismet/GameplayStatics.h"
#include "MyAssets/Characters/Enemy/CPP_Enemy_Boss.h"

// Sets default values
ACPP_BossActivationVolume::ACPP_BossActivationVolume()
{
	ActivationCollider = CreateDefaultSubobject<UBoxComponent>(TEXT("Attack Collider"));
	ActivationCollider->SetupAttachment(RootComponent);
	ActivationCollider->OnComponentBeginOverlap.AddDynamic(this, &ACPP_BossActivationVolume::OnBeginOverlap);


 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}



void ACPP_BossActivationVolume::OnBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) {
	ACPP_PlayerChar* player = Cast<ACPP_PlayerChar>(OtherActor);
	{
		if (!bHasActivatedBoss) {

			if (player) {
				//~~~use a delegate to tell the boss to activate and block the path for the player
				OnBossArenaReached.Broadcast();
				/*
				if (HealthBarWidgetClass) {
					HealthBarWidgetInstance = CreateWidget<UCPP_BossHealthBar>(GetWorld(), HealthBarWidgetClass);
					if (HealthBarWidgetInstance) {
						HealthBarWidgetInstance->AddToViewport();
						HealthBarWidgetInstance->SetBossHealthBarMax(bossHP);
					}
				}
				if (enemyBoss) {
					if (ACPP_EnemyAiController* enemyController = Cast<ACPP_EnemyAiController>(enemyBoss->GetController())) {
						enemyController->GetBlackboardComponent()->SetValueAsBool("IsBossActivated", true);
					}
				}
				*/
			}
			
			bHasActivatedBoss = true;
		}
	}
}
