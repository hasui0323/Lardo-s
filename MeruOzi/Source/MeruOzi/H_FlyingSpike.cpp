#include "H_FlyingSpike.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

#include "Components/WidgetComponent.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"

#include "FCharacter.h"

#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "CheckpointGameInstance.h"

AH_FlyingSpike::AH_FlyingSpike()
{
    PrimaryActorTick.bCanEverTick = true;

    //メッシュコンポーネントを作成
    SpikeMeshComponent =
        CreateDefaultSubobject<UStaticMeshComponent>(
            TEXT("SpikeMeshComponent")
        );

    //メッシュをActorのルートに設定する
    SetRootComponent(SpikeMeshComponent);

    // カウントダウン表示用Widgetを作成
    SpikeTimerWidgetComponent =
        CreateDefaultSubobject<UWidgetComponent>(
            TEXT("SpikeTimerWidgetComponent")
        );

    // ケーキ本体にWidgetを取り付ける
    SpikeTimerWidgetComponent->SetupAttachment(
        RootComponent
    );

    // ワールド空間に表示
    SpikeTimerWidgetComponent->SetWidgetSpace(
        EWidgetSpace::World
    );

    // 表示サイズ
    SpikeTimerWidgetComponent->SetDrawSize(
        FVector2D(200.0f, 100.0f)
    );

    // 初期状態では非表示
    SpikeTimerWidgetComponent->SetVisibility(false);

    //衝突判定を有効にする
    SpikeMeshComponent->SetCollisionEnabled(
        ECollisionEnabled::QueryAndPhysics
    );

    //動的オブジェクトと衝突する設定にする
    SpikeMeshComponent->SetCollisionProfileName(
        TEXT("BlockAllDynamic")
    );

    //初期状態では、とげのメッシュを未定にする
    SpikeMesh = nullptr;
}

void AH_FlyingSpike::BeginPlay()
{
    Super::BeginPlay();

    // 飛んでいるとげは発射処理を行わない
    if (!bIsProjectile)
    {
        UCheckpointGameInstance* GameInstance =
            Cast<UCheckpointGameInstance>(
                UGameplayStatics::GetGameInstance(this)
            );

        APawn* PlayerPawn =
            UGameplayStatics::GetPlayerPawn(GetWorld(), 0);

        // GameInstanceに初期位置がまだ保存されていない場合
        if (GameInstance &&
            !GameInstance->bHasInitialPlayerLocation &&
            PlayerPawn)
        {
            GameInstance->InitialPlayerLocation =
                PlayerPawn->GetActorLocation();

            GameInstance->InitialPlayerRotation =
                PlayerPawn->GetActorRotation();

            GameInstance->bHasInitialPlayerLocation = true;

            UE_LOG(
                LogTemp,
                Warning,
                TEXT("Initial Position Saved: %s"),
                *GameInstance->InitialPlayerLocation.ToString()
            );
        }

        ScheduleNextShot();
    }
}


void AH_FlyingSpike::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // 発射装置の場合
    if (!bIsProjectile)
    {
        UpdateCountdownDisplay();

        // プレイヤーを取得
        APawn* PlayerPawn =
            UGameplayStatics::GetPlayerPawn(GetWorld(), 0);

        if (PlayerPawn && SpikeTimerWidgetComponent)
        {
            // Widgetからプレイヤーへの方向
            FVector Direction =
                PlayerPawn->GetActorLocation()
                - SpikeTimerWidgetComponent->GetComponentLocation();

            // 上下方向の傾きをなくす
            Direction.Z = 0.0f;

            // プレイヤー方向に向ける
            if (!Direction.IsNearlyZero())
            {
                FRotator LookRotation = Direction.Rotation();

                SpikeTimerWidgetComponent->SetWorldRotation(
                    LookRotation
                );
            }
        }

        // 発射装置はここで処理を終了
        return;
    }

    // 飛んでいる時間を計測
    ElapsedTime += DeltaTime;

    // 寿命に達したら、とげを削除する
    if (ElapsedTime >= SpikeLifeTime)
    {
        Destroy();
        return;
    }

    // とげを直線的に移動させる
    FHitResult Hit;

    AddActorWorldOffset(
        ProjectileDirection * SpikeSpeed * DeltaTime,
        true,
        &Hit
    );

    // 壁や床などに当たったら消滅
    if (Hit.bBlockingHit)
    {
        // 衝突した相手がプレイヤーか確認
        APawn* HitPawn = Cast<APawn>(Hit.GetActor());
        APawn* PlayerPawn =
            UGameplayStatics::GetPlayerPawn(GetWorld(), 0);

        if (HitPawn && HitPawn == PlayerPawn)
        {
            HandlePlayerHit();
        }

        // とげは衝突したら消す
        Destroy();
    }
}


// カウントダウン表示を更新する
void AH_FlyingSpike::UpdateCountdownDisplay()
{
    if (!SpikeTimerWidgetComponent || !GetWorld())
    {
        return;
    }

    // Widgetを取得
    UUserWidget* TimerWidget =
        SpikeTimerWidgetComponent->GetUserWidgetObject();

    if (!TimerWidget)
    {
        return;
    }

    // CountdownTextを取得
    UTextBlock* CountdownText =
        Cast<UTextBlock>(
            TimerWidget->GetWidgetFromName(
                TEXT("CountdownText")
            )
        );

    if (!CountdownText)
    {
        return;
    }

    // 発射タイマーが動いていなければ終了
    if (!GetWorld()->GetTimerManager().IsTimerActive(
        FireTimerHandle))
    {
        return;
    }

    // カウントダウン開始からの経過時間
    const float CountdownElapsedTime =
        GetWorld()->GetTimeSeconds() - CountdownStartTime;

    // カウントダウン時間を超えたら0を表示
    int32 RemainingSeconds = 0;

    if (CountdownElapsedTime < CountdownDuration)
    {
        RemainingSeconds = FMath::CeilToInt(
            CountdownDuration - CountdownElapsedTime
        );
    }

    // 数字が変わったときだけ更新
    if (RemainingSeconds != LastDisplayedCountdown)
    {
        CountdownText->SetText(
            FText::AsNumber(RemainingSeconds)
        );

        LastDisplayedCountdown = RemainingSeconds;
    }
}

//飛翔するとげの初期設定を行う
void AH_FlyingSpike::InitializeProjectile(
    UStaticMesh* InMesh,
    FVector InDirection,
    float InSpeed,
    float InLifeTime,
    FRotator InRotationOffset
)
{
    //このActorを飛翔用として設定する
    bIsProjectile = true;

    //飛ばすメッシュを設定する
    SpikeMeshComponent->SetStaticMesh(InMesh);

    //衝突判定を有効にする
    SpikeMeshComponent->SetCollisionEnabled(
        ECollisionEnabled::QueryAndPhysics
    );

    //動的オブジェクトと衝突する設定にする
    SpikeMeshComponent->SetCollisionProfileName(
        TEXT("BlockAllDynamic")
    );

    //発射方向を正規化する
    ProjectileDirection = InDirection.GetSafeNormal();

    //法王が未定ならX軸方向の正方向を使用する
    if (ProjectileDirection.IsNearlyZero())
    {
        ProjectileDirection = FVector::ForwardVector;
    }

    //速度と飛ぶ時間を設定する
    SpikeSpeed = InSpeed;
    SpikeLifeTime = InLifeTime;
    //経過時間をリセットする
    ElapsedTime = 0.0f;

    // Actorを飛ぶ方向に向ける
    SetActorRotation(ProjectileDirection.Rotation());

    // メッシュの向きだけ補正する
    SpikeMeshComponent->SetRelativeRotation(
        InRotationOffset
    );
}

//次の発車時間をランダムに決定する
void AH_FlyingSpike::ScheduleNextShot()
{
    //ワールドが存在しない倍は処理を終了する
    if (!GetWorld())
    {
        return;
    }

    //最大値と最小値を整理する
    const float MinInterval = FMath::Min(
        MinFireInterval,
        MaxFireInterval
    );

    const float MaxInterval = FMath::Max(
        MinFireInterval,
        MaxFireInterval
    );

    //ランダムな時間が経過したら発射処理を1買い実行する
    const float RandomInterval = FMath::FRandRange(
        MinInterval,
        MaxInterval
    );

    // カウントダウン時間を整数にする
    CountdownDuration = FMath::CeilToFloat(RandomInterval);

    // カウントダウン開始時刻を保存
    CountdownStartTime = GetWorld()->GetTimeSeconds();

    // 0を表示する時間
    float ZeroDisplayTime = 1.0f;

    // カウントダウン時間 + 0表示時間で発射
    GetWorld()->GetTimerManager().SetTimer(
        FireTimerHandle,
        this,
        &AH_FlyingSpike::FireSpike,
        CountdownDuration + ZeroDisplayTime,
        false
    );

    // 表示した数字をリセット
    LastDisplayedCountdown = -1;

    // カウントダウンを表示
    SpikeTimerWidgetComponent->SetVisibility(true);

    // 最初の数字を表示
    UpdateCountdownDisplay();
}

//とげを発射する
void AH_FlyingSpike::FireSpike()
{
    //ワールドが存在しない場合は処理を終了する
    if (!GetWorld())
    {
        return;
    }

    // 発射時にカウントダウンを非表示にする
    SpikeTimerWidgetComponent->SetVisibility(false);

    // 表示数字をリセット
    LastDisplayedCountdown = -1;

    //とげのメッシュが設定されていない場合は発射しない
    if (!SpikeMesh)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("H_FlyingSpike: SpikeMesh is not set")
        );

        //メッシュ未定でも次の発射を予約する
        ScheduleNextShot();
        return;
    }

    //発射方向を正規化する
    FVector Direction = LaunchDirection.GetSafeNormal();

    //方向が未定ならActorの前方向を使用する
    if (Direction.IsNearlyZero())
    {
        Direction = GetActorForwardVector();
    }

    // 発射位置を計算
    const FVector SpawnLocation =
        GetActorLocation()
        + GetActorRotation().RotateVector(SpawnOffset);

    //とげを飛ぶ方向に向ける
    const FRotator SpawnRotation = Direction.Rotation();

    //生成するActorの位置と回転を設定する
    const FTransform SpawnTransform(
        SpawnRotation,
        SpawnLocation,
        FVector::OneVector
    );

    // 同じクラスのActorを、とげとして生成する
    AH_FlyingSpike* NewSpike =
        GetWorld()->SpawnActorDeferred<AH_FlyingSpike>(
            GetClass(),
            SpawnTransform,
            this,
            nullptr,
            ESpawnActorCollisionHandlingMethod::AlwaysSpawn
        );

    //Actorがっ正常に生成された場合
    if (NewSpike)
    {
        // BeginPlayより前に飛翔用として設定する
        NewSpike->InitializeProjectile(
            SpikeMesh,
            Direction,
            SpikeSpeed,
            SpikeLifeTime,
            SpikeRotationOffset
        );

        //初期設定を完了してActorを有効にする
        NewSpike->FinishSpawning(SpawnTransform);
    }

    // 次の発射を予約する
    ScheduleNextShot();
}

void AH_FlyingSpike::HandlePlayerHit()
{
    APawn* PlayerPawn =
        UGameplayStatics::GetPlayerPawn(GetWorld(), 0);

    if (!PlayerPawn)
    {
        return;
    }

    // AFCharacterにキャストして残機を減らす
    AFCharacter* Player = Cast<AFCharacter>(PlayerPawn);

    if (Player)
    {
        Player->DecreaseLife();
    }

    // GameInstanceを取得
    UCheckpointGameInstance* GameInstance =
        Cast<UCheckpointGameInstance>(
            UGameplayStatics::GetGameInstance(this)
        );

    if (!GameInstance)
    {
        return;
    }

    // 初期位置を取得
    FVector RespawnLocation =
        GameInstance->InitialPlayerLocation;

    FRotator RespawnRotation =
        GameInstance->InitialPlayerRotation;

    // チェックポイント通過済みならチェックポイントを優先
    if (GameInstance->bHasCheckpoint)
    {
        RespawnLocation =
            GameInstance->SavedCheckpointLocation;

        RespawnRotation =
            GameInstance->SavedCheckpointRotation;
    }

    // 移動を停止
    if (PlayerPawn->GetMovementComponent())
    {
        PlayerPawn->GetMovementComponent()->StopMovementImmediately();
    }

    // 保存した位置へ戻す
    PlayerPawn->SetActorLocation(
        RespawnLocation,
        false,
        nullptr,
        ETeleportType::TeleportPhysics
    );

    // 保存した向きへ戻す
    PlayerPawn->SetActorRotation(RespawnRotation);

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("Respawn Location: %s"),
        *RespawnLocation.ToString()
    );
}