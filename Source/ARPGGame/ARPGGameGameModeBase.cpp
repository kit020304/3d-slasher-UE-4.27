// Copyright Epic Games, Inc. All Rights Reserved.
// Created By Tong

#include "ARPGGameGameModeBase.h"
#include "PlayerChar.h"
#include "PlayerCharController.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "SwordAIChar.h"
#include "ArrowAIChar.h"
#include "Blueprint/UserWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Kismet/KismetMathLibrary.h"
#include "HighScoreSaveGame.h"
#include "Sound/SoundCue.h"
#include "Components/AudioComponent.h"
#include "AIController.h"
#include "AITypes.h"
#include "EngineUtils.h"                                   
#include "BehaviorTree/BehaviorTreeComponent.h"            

AARPGGameGameModeBase::AARPGGameGameModeBase()
{
    PrimaryActorTick.bStartWithTickEnabled = true;
    PrimaryActorTick.bCanEverTick = true;

    // Игра начинается с 1 жизни
    Lives = 1;
    Score = 0;
    EnemyNum = 0;
    KilledEmemy = 0;
    HitCount = 0;
    HitCountFrame = 0;
    IsGameOver = false;

    DefaultPawnClass = APlayerChar::StaticClass();
    PlayerControllerClass = APlayerCharController::StaticClass();

    // Загрузка виджетов
    static ConstructorHelpers::FClassFinder<UUserWidget> ScreenWidgetFinder(TEXT("/Game/UI/GamePlayScreen.GamePlayScreen_C"));
    if (ScreenWidgetFinder.Succeeded()) ScreenWidget = ScreenWidgetFinder.Class;

    static ConstructorHelpers::FClassFinder<UUserWidget> GameOverWidgetFinder(TEXT("/Game/UI/RestartScreen.RestartScreen_C"));
    if (GameOverWidgetFinder.Succeeded()) GameOverWidget = GameOverWidgetFinder.Class;

    static ConstructorHelpers::FClassFinder<UUserWidget> HitCountWidgetFinder(TEXT("/Game/UI/ComboWidget.ComboWidget_C"));
    if (HitCountWidgetFinder.Succeeded()) HitCountWidget = HitCountWidgetFinder.Class;

    static ConstructorHelpers::FObjectFinder<USoundCue> MusicFinder(TEXT("SoundCue'/Game/Sounds/BackgroudMusicCue.BackgroudMusicCue'"));
    if (MusicFinder.Succeeded())
    {
        BackgroundMusicCue = MusicFinder.Object;
    }
}

// Воскрешение
void AARPGGameGameModeBase::ReLive()
{
    if (Lives > 1)
    {
        Lives--;
        FTransform StartTransform = FindPlayerStart(UGameplayStatics::GetPlayerController(GetWorld(), 0))->GetActorTransform();
        APlayerChar* NewPlayer = GetWorld()->SpawnActor<APlayerChar>(APlayerChar::StaticClass(), StartTransform);
        UGameplayStatics::GetPlayerController(GetWorld(), 0)->Possess(NewPlayer);
    }
    else
    {
        GameOver();
    }
}

void AARPGGameGameModeBase::ScoreAdd(int val)
{
    if (val == 10) ++KilledEmemy;
    ++HitCount;

    if (HitCountText) HitCountText->SetText(FText::FromString(FString::FromInt(HitCount)));
    if (HitCountUserWidget)
    {
        HitCountUserWidget->RemoveFromViewport();
        HitCountUserWidget->AddToViewport();
    }

    Score += val;
}

void AARPGGameGameModeBase::SpawnEnemy()
{
    FVector PlayerLocation = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)->GetActorLocation();
    UNavigationSystemV1* NavMesh = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    if (NavMesh)
    {
        FNavLocation RandomPt;
        if (NavMesh->GetRandomReachablePointInRadius(PlayerLocation, 10000.f, RandomPt))
        {
            if (UKismetMathLibrary::RandomBool())
            {
                GetWorld()->SpawnActor<ASwordAIChar>(ASwordAIChar::StaticClass(), RandomPt.Location, FRotator::ZeroRotator);
            }
            else
            {
                GetWorld()->SpawnActor<AArrowAIChar>(AArrowAIChar::StaticClass(), RandomPt.Location, FRotator::ZeroRotator);
            }
        }
    }
}

void AARPGGameGameModeBase::GameOver()
{
    if (CurrentWidget)
    {
        CurrentWidget->RemoveFromViewport();
    }

    CurrentWidget = CreateWidget<UUserWidget>(GetWorld(), GameOverWidget);
    if (CurrentWidget)
    {
        FinalScoreText = Cast<UTextBlock>(CurrentWidget->GetWidgetFromName(TEXT("TextBlock_3")));
        if (FinalScoreText) FinalScoreText->SetText(FText::FromString(FString::FromInt(Score)));
        CurrentWidget->AddToViewport();
    }

    IsGameOver = true;

    UHighScoreSaveGame* SaveGame = Cast<UHighScoreSaveGame>(UGameplayStatics::CreateSaveGameObject(UHighScoreSaveGame::StaticClass()));

    if (UGameplayStatics::DoesSaveGameExist(TEXT("HighScoreSlot"), 0))
    {
        SaveGame = Cast<UHighScoreSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("HighScoreSlot"), 0));
    }

    FHighScoreEntry NewEntry;
    NewEntry.PlayerName = SaveGame->LastPlayerName.IsEmpty() ? TEXT("Player") : SaveGame->LastPlayerName;
    NewEntry.Score = Score;

    SaveGame->HighScores.Add(NewEntry);

    // Сортируем по убыванию
    SaveGame->HighScores.Sort([](const FHighScoreEntry& A, const FHighScoreEntry& B)
        {
            return A.Score > B.Score;
        });

    // Оставляем только топ-10
    if (SaveGame->HighScores.Num() > 10)
    {
        SaveGame->HighScores.RemoveAt(10, SaveGame->HighScores.Num() - 10);
    }

    UGameplayStatics::SaveGameToSlot(SaveGame, TEXT("HighScoreSlot"), 0);

    for (TActorIterator<AAIController> It(GetWorld()); It; ++It)
    {
        AAIController* AIC = *It;
        if (AIC && AIC->IsValidLowLevel())
        {
            AIC->StopMovement();

            if (UBehaviorTreeComponent* BTComp = Cast<UBehaviorTreeComponent>(AIC->GetBrainComponent()))
            {
                BTComp->StopTree(EBTStopMode::Safe);
            }

            if (APawn* Pawn = AIC->GetPawn())
            {
                Pawn->Destroy();
            }

            AIC->Destroy();
        }
    }

    // Принудительная сборка мусора — спасает от Access Violation
    GetWorld()->ForceGarbageCollection();

    if (BackgroundMusicComponent)
    {
        BackgroundMusicComponent->Stop();
    }

    FTimerHandle TimerHandle;
    GetWorldTimerManager().SetTimer(TimerHandle, [this]()
        {
            UGameplayStatics::OpenLevel(GetWorld(), FName("MainMenuLevel"));
        }, 3.0f, false);
}

void AARPGGameGameModeBase::HitCountReset()
{
    HitCount = 0;
    HitCountFrame = 0;
    HitCountSave = 0;
    if (HitCountUserWidget) HitCountUserWidget->RemoveFromViewport();
}

void AARPGGameGameModeBase::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    // === ЗАЩИТА ОТ КРАША В МЕНЮ ===
    APlayerChar* PlayerChar = Cast<APlayerChar>(UGameplayStatics::GetPlayerPawn(GetWorld(), 0));
    if (!PlayerChar || !PlayerChar->IsValidLowLevel())
    {
        return; // игрок мёртв или в меню — ничего не делаем
    }

    APlayerChar* PC = Cast<APlayerChar>(UGameplayStatics::GetPlayerPawn(GetWorld(), 0));
    if (PC)
    {
        if (HPBarProgress) HPBarProgress->SetPercent(PC->CurrentHP / PC->MaxHP);
    }

    if (ScoreText) ScoreText->SetText(FText::FromString(FString::FromInt(Score)));
    if (EnemyCountText) EnemyCountText->SetText(FText::FromString(FString::FromInt(KilledEmemy)));
    if (LivesText) LivesText->SetText(FText::FromString(FString::FromInt(Lives)));

    // Логика комбо
    if (HitCount == HitCountSave)
    {
        if (++HitCountFrame > 600) HitCountReset();
    }
    else
    {
        HitCountFrame = 0;
        HitCountSave = HitCount;
    }

    // Спавн врагов
    if (EnemyNum < 10)
    {
        ++EnemyNum;
        SpawnEnemy();
    }

    // Подсчёт живых врагов каждые 10 сек
    float NowTime = UGameplayStatics::GetTimeSeconds(GetWorld());
    if ((int)NowTime % 10 == 0 && (int)NowTime != LastEnemyCountTime)
    {
        LastEnemyCountTime = (int)NowTime;
        TArray<AActor*> FoundActors;
        UGameplayStatics::GetAllActorsOfClass(GetWorld(), ASwordAIChar::StaticClass(), FoundActors);
        int32 SwordCount = FoundActors.Num();
        FoundActors.Empty();
        UGameplayStatics::GetAllActorsOfClass(GetWorld(), AArrowAIChar::StaticClass(), FoundActors);
        EnemyNum = SwordCount + FoundActors.Num();
    }
}

void AARPGGameGameModeBase::BeginPlay()
{
    Super::BeginPlay();

    APlayerController* PC = GetWorld()->GetFirstPlayerController();
    if (PC)
    {
        PC->bShowMouseCursor = false;
        PC->SetIgnoreMoveInput(false);
        PC->SetIgnoreLookInput(false);

        FInputModeGameOnly GameMode;
        PC->SetInputMode(GameMode);
    }

    CurrentWidget = CreateWidget<UUserWidget>(GetWorld(), ScreenWidget);
    HitCountUserWidget = CreateWidget<UUserWidget>(GetWorld(), HitCountWidget);

    if (CurrentWidget) CurrentWidget->AddToViewport();

    if (BackgroundMusicCue)
    {
        BackgroundMusicComponent = NewObject<UAudioComponent>(this);
        BackgroundMusicComponent->SetSound(BackgroundMusicCue);
        BackgroundMusicComponent->Play();
    }

    PostInitializeComponents();
}

void AARPGGameGameModeBase::PostInitializeComponents()
{
    Super::PostInitializeComponents();

    if (CurrentWidget)
    {
        HPBarProgress = Cast<UProgressBar>(CurrentWidget->GetWidgetFromName(TEXT("ProgressBar_0")));
        if (HPBarProgress) HPBarProgress->SetPercent(1.f);

        ScoreText = Cast<UTextBlock>(CurrentWidget->GetWidgetFromName(TEXT("Score")));
        if (ScoreText) ScoreText->SetText(FText::FromString(FString::FromInt(Score)));

        EnemyCountText = Cast<UTextBlock>(CurrentWidget->GetWidgetFromName(TEXT("EnemyCount")));
        if (EnemyCountText) EnemyCountText->SetText(FText::FromString(FString::FromInt(KilledEmemy)));

        LivesText = Cast<UTextBlock>(CurrentWidget->GetWidgetFromName(TEXT("LiveNumber")));
        if (LivesText) LivesText->SetText(FText::FromString(FString::FromInt(Lives)));
    }

    if (HitCountUserWidget)
    {
        HitCountText = Cast<UTextBlock>(HitCountUserWidget->GetWidgetFromName(TEXT("ComboText")));
        if (HitCountText) HitCountText->SetText(FText::FromString(FString::FromInt(HitCount)));
    }
}