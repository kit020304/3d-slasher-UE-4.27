#include "MainMenuWidget.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "HighScoreSaveGame.h"
#include "HighScoresWidget.h"
#include "Engine/World.h"
#include "EngineUtils.h"

UMainMenuWidget::UMainMenuWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    static ConstructorHelpers::FClassFinder<UHighScoresWidget> HSWidget(TEXT("/Game/UI/WBP_HighScores.WBP_HighScores_C"));
    if (HSWidget.Succeeded())
    {
        HighScoresWidgetClass = HSWidget.Class;
    }
}

void UMainMenuWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // === ЧИСТИМ ВСЁ ОТ ИГРЫ (простой и безопасный способ) ===
    APlayerController* PC = GetWorld()->GetFirstPlayerController();
    if (PC)
    {
        PC->bShowMouseCursor = true;
        PC->SetInputMode(FInputModeUIOnly());

        // Убираем все старые виджеты (кроме текущего меню)
        for (TObjectIterator<UUserWidget> It; It; ++It)
        {
            UUserWidget* Widget = *It;
            if (Widget && Widget != this && Widget->IsInViewport())
            {
                Widget->RemoveFromParent();
            }
        }
    }

    // === ТВОЙ КОД МЕНЮ ===
    if (StartButton) StartButton->OnClicked.AddDynamic(this, &UMainMenuWidget::OnStartClicked);
    if (HighScoreButton) HighScoreButton->OnClicked.AddDynamic(this, &UMainMenuWidget::OnHighScoreClicked);
    if (QuitButton) QuitButton->OnClicked.AddDynamic(this, &UMainMenuWidget::OnQuitClicked);

    if (TitleText) TitleText->SetText(FText::FromString(TEXT("The Last Guard")));

    LoadHighScores();

    if (NameTextBox && !LastPlayerName.IsEmpty())
    {
        NameTextBox->SetText(FText::FromString(LastPlayerName));
    }

   /* ShowHighScores(false);*/
}

// === НАЧАТЬ ИГРУ ===
void UMainMenuWidget::OnStartClicked()
{
    FString PlayerName = NameTextBox ? NameTextBox->GetText().ToString() : TEXT("Player");
    if (PlayerName.IsEmpty()) PlayerName = TEXT("Player");

    UHighScoreSaveGame* Save = Cast<UHighScoreSaveGame>(UGameplayStatics::CreateSaveGameObject(UHighScoreSaveGame::StaticClass()));
    if (UGameplayStatics::DoesSaveGameExist(TEXT("HighScoreSlot"), 0))
    {
        Save = Cast<UHighScoreSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("HighScoreSlot"), 0));
    }
    Save->LastPlayerName = PlayerName;
    UGameplayStatics::SaveGameToSlot(Save, TEXT("HighScoreSlot"), 0);

    UGameplayStatics::OpenLevel(GetWorld(), FName("World"));
}

// === РЕКОРДЫ ===
void UMainMenuWidget::OnHighScoreClicked()
{
    if (HighScoresWidgetClass)
    {
        CreateWidget<UHighScoresWidget>(GetWorld(), HighScoresWidgetClass)->AddToViewport(10);
    }
}

// === ВЫХОД ===
void UMainMenuWidget::OnQuitClicked()
{
    UKismetSystemLibrary::QuitGame(GetWorld(), GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false);
}

// === ЗАГРУЗКА РЕКОРДОВ ===
void UMainMenuWidget::LoadHighScores()
{
    if (UGameplayStatics::DoesSaveGameExist(TEXT("HighScoreSlot"), 0))
    {
        UHighScoreSaveGame* Save = Cast<UHighScoreSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("HighScoreSlot"), 0));
        if (Save)
        {
            HighScores = Save->HighScores;
            LastPlayerName = Save->LastPlayerName;
        }
    }
}

// === ПОКАЗАТЬ/СКРЫТЬ ВСТРОЕННУЮ ТАБЛИЦУ ===
//void UMainMenuWidget::ShowHighScores(bool bShow)
//{
//    if (!HighScoreBox) return;
//    HighScoreBox->ClearChildren();
//
//    if (bShow && HighScores.Num() > 0)
//    {
//        for (int32 i = 0; i < FMath::Min(10, HighScores.Num()); ++i)
//        {
//            FString Line = FString::Printf(TEXT("%d. %s — %d"), i + 1, *HighScores[i].PlayerName, HighScores[i].Score);
//            UTextBlock* Entry = NewObject<UTextBlock>(this);
//            Entry->SetText(FText::FromString(Line));
//            HighScoreBox->AddChildToVerticalBox(Entry);
//        }
//    }
//}