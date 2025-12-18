#include "HighScoresWidget.h"
#include "Components/VerticalBox.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "HighScoreSaveGame.h"

void UHighScoresWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (ClearButton)  ClearButton->OnClicked.AddDynamic(this, &UHighScoresWidget::OnClearClicked);
    if (CloseButton)  CloseButton->OnClicked.AddDynamic(this, &UHighScoresWidget::OnCloseClicked);

    LoadAndDisplayScores();
}

void UHighScoresWidget::LoadAndDisplayScores()
{
    if (!ScoresListBox) return;

    ScoresListBox->ClearChildren();

    // === ЗАГОЛОВОК ===
    UTextBlock* Header = NewObject<UTextBlock>(this);
    Header->SetText(FText::FromString(TEXT("ТАБЛИЦА РЕКОРДОВ")));

    // ← ПРАВИЛЬНЫЙ СИНТАКСИС ДЛЯ UE4.27
    FSlateFontInfo HeaderFont = FSlateFontInfo(FPaths::EngineContentDir() / TEXT("Slate/Fonts/Roboto-Bold.ttf"), 48);
    Header->SetFont(HeaderFont);
    Header->SetColorAndOpacity(FLinearColor::White);
    Header->SetShadowOffset(FVector2D(2, 2));
    Header->SetShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.9f));
    ScoresListBox->AddChildToVerticalBox(Header);

    // === ЗАГРУЗКА РЕКОРДОВ ===
    TArray<FHighScoreEntry> Scores;
    if (UGameplayStatics::DoesSaveGameExist(TEXT("HighScoreSlot"), 0))
    {
        UHighScoreSaveGame* Save = Cast<UHighScoreSaveGame>(UGameplayStatics::LoadGameFromSlot(TEXT("HighScoreSlot"), 0));
        if (Save) Scores = Save->HighScores;
    }

    Scores.Sort([](const FHighScoreEntry& A, const FHighScoreEntry& B) { return A.Score > B.Score; });

    if (Scores.Num() == 0)
    {
        UTextBlock* Empty = NewObject<UTextBlock>(this);
        Empty->SetText(FText::FromString(TEXT("Рекордов пока нет")));

        FSlateFontInfo NormalFont = FSlateFontInfo(FPaths::EngineContentDir() / TEXT("Slate/Fonts/Roboto-Regular.ttf"), 36);
        Empty->SetFont(NormalFont);
        Empty->SetColorAndOpacity(FLinearColor::Gray);
        ScoresListBox->AddChildToVerticalBox(Empty);
    }
    else
    {
        for (int32 i = 0; i < Scores.Num(); ++i)
        {
            FString Line = FString::Printf(TEXT("%d. %s — %d"), i + 1, *Scores[i].PlayerName, Scores[i].Score);
            UTextBlock* Entry = NewObject<UTextBlock>(this);
            Entry->SetText(FText::FromString(Line));

            FSlateFontInfo EntryFont = FSlateFontInfo(FPaths::EngineContentDir() / TEXT("Slate/Fonts/Roboto-Regular.ttf"), 36);
            Entry->SetFont(EntryFont);
            Entry->SetColorAndOpacity(FLinearColor::White);
            ScoresListBox->AddChildToVerticalBox(Entry);
        }
    }
}

void UHighScoresWidget::OnClearClicked()
{
    UHighScoreSaveGame* Save = Cast<UHighScoreSaveGame>(UGameplayStatics::CreateSaveGameObject(UHighScoreSaveGame::StaticClass()));
    Save->HighScores.Empty();
    UGameplayStatics::SaveGameToSlot(Save, TEXT("HighScoreSlot"), 0);

    LoadAndDisplayScores();
}

void UHighScoresWidget::OnCloseClicked()
{
    RemoveFromParent();
}