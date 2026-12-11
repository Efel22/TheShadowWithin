// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CPP_PathBlockage.generated.h"


class UBoxComponent;
class ACPP_BossActivationVolume;

UCLASS()
class THESHADOWWITHIN_API ACPP_PathBlockage : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ACPP_PathBlockage();

protected:

	//Boss Activation
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss Activation")
	ACPP_BossActivationVolume* activationVolume;

	//UFUNCTION(BlueprintImplementableEvent)
	//void BlockReturnPath();

public:	
	


};
