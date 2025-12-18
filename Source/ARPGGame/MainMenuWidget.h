// MainMenuWidget.h
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HighScoreSaveGame.h"
#include "HighScoresWidget.h"                 // ← Обязательно!
#include "MainMenuWidget.generated.h"

UCLASS()
class ARPGGAME_API UMainMenuWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // ← ВАЖНО: конструктор с FObjectInitializer!
    UMainMenuWidget(const FObjectInitializer& ObjectInitializer);

protected:
    virtual void NativeConstruct() override;

    // === ВИДЖЕТЫ ИЗ BLUEPRINT ===
    UPROPERTY(meta = (BindWidget))
    class UTextBlock* TitleText;

    UPROPERTY(meta = (BindWidget))
    class UEditableTextBox* NameTextBox;           

    UPROPERTY(meta = (BindWidget))
    class UButton* StartButton;

    UPROPERTY(meta = (BindWidget))
    class UButton* HighScoreButton;

    UPROPERTY(meta = (BindWidget))
    class UButton* QuitButton;

    /*UPROPERTY(meta = (BindWidget))
    class UVerticalBox* HighScoreBox;*/

    // === ОКНО РЕКОРДОВ ===
    UPROPERTY(EditAnywhere, Category = "UI")
    TSubclassOf<UHighScoresWidget> HighScoresWidgetClass;

    // === РЕКОРДЫ ===
    TArray<FHighScoreEntry> HighScores;
    FString LastPlayerName;

    // === ФУНКЦИИ ===
    UFUNCTION()
    void OnStartClicked();

    UFUNCTION()
    void OnHighScoreClicked();

    UFUNCTION()
    void OnQuitClicked();

    void LoadHighScores();
    /*void ShowHighScores(bool bShow);*/
};