// Fill out your copyright notice in the Description page of Project Settings.


#include "FBGMActor.h"
#include "Components/AudioComponent.h"

// Sets default values
AFBGMActor::AFBGMActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

    // BGM再生用コンポーネントを作成
    BGMAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("BGMAudio"));

    // 自動再生を無効にする
    BGMAudio->bAutoActivate = false;

    // ルートコンポーネントに設定
    RootComponent = BGMAudio;
}

// Called when the game starts or when spawned
void AFBGMActor::BeginPlay()
{
	Super::BeginPlay();
	
    // BGMが設定されている場合
    if (BGM != nullptr)
    {
        // 再生する音声を設定
        BGMAudio->SetSound(BGM);

        // BGMを再生
        BGMAudio->Play();
    }
}