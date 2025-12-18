#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameFramework/SaveGame.h"
#include "HighScoreSaveGame.generated.h"

USTRUCT(BlueprintType)
struct FHighScoreEntry
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FString PlayerName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 Score = 0;
};

UCLASS()
class ARPGGAME_API UHighScoreSaveGame : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FString LastPlayerName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TArray<FHighScoreEntry> HighScores;
};