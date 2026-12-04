// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CPP_BossActivationVolume.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnBossArenaReached);

class UBoxComponent;
class UCPP_BossHealthBar;
class ACPP_PlayerChar;
class ACPP_Enemy_Boss;

UCLASS()
class THESHADOWWITHIN_API ACPP_BossActivationVolume : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ACPP_BossActivationVolume();

protected:
	// Called when the game starts or when spawned
	//virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UBoxComponent* ActivationCollider;

	UFUNCTION()
	void OnBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	// UI connection
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UCPP_BossHealthBar> HealthBarWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI")
	float bossHP;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss")
	ACPP_Enemy_Boss* enemyBoss;


	bool bHasActivatedBoss = false;

	UPROPERTY()
	UCPP_BossHealthBar* HealthBarWidgetInstance;

public:	
	// Called every frame
	//virtual void Tick(float DeltaTime) override;

	UPROPERTY(BlueprintAssignable, Category = "Boss Arena")
	FOnBossArenaReached OnBossArenaReached;

};
