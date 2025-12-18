#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HighScoresWidget.generated.h"

UCLASS()
class ARPGGAME_API UHighScoresWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;

    // ← ПРАВИЛЬНЫЕ ИМЕНА! (точно как в Blueprint)
    UPROPERTY(meta = (BindWidget))
    class UVerticalBox* ScoresListBox;

    UPROPERTY(meta = (BindWidget))
    class UButton* ClearButton;

    UPROPERTY(meta = (BindWidget))
    class UButton* CloseButton;

    UFUNCTION()
    void OnClearClicked();

    UFUNCTION()
    void OnCloseClicked();

private:
    void LoadAndDisplayScores();
};