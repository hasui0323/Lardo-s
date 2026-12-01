// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FBGMActor.generated.h"

class UAudioComponent;
class USoundBase;

UCLASS()
class MERUOZI_API AFBGMActor : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AFBGMActor();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// BGM再生用コンポーネント
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "BGM")
	UAudioComponent* BGMAudio;

	// 再生するBGM
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BGM")
	USoundBase* BGM;
};
