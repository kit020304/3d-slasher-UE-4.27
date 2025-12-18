// Created By Tong
#include "PlayerCharController.h"
#include "PlayerChar.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/KismetSystemLibrary.h"

APlayerCharController::APlayerCharController()
{
    // Радиальный блюр
    static ConstructorHelpers::FObjectFinder<UMaterialInstanceConstant> CameraScreenEffect(TEXT("MaterialInstanceConstant'/Game/Material/PostProcessInstance.PostProcessInstance'"));
    if (CameraScreenEffect.Succeeded())
    {
        post = CameraScreenEffect.Object;
    }

    // Загружаем виджет паузы (если он есть)
    static ConstructorHelpers::FClassFinder<UUserWidget> PauseWidgetFinder(TEXT("/Game/UI/WBP_PauseMenu.WBP_PauseMenu_C"));
    if (PauseWidgetFinder.Succeeded())
    {
        PauseMenuWidgetClass = PauseWidgetFinder.Class;
    }
}

void APlayerCharController::SetupInputComponent()
{
    Super::SetupInputComponent();

    if (InputComponent)
    {
        InputComponent->BindAxis("MoveForward", this, &APlayerCharController::MoveForward);
        InputComponent->BindAxis("MoveRight", this, &APlayerCharController::MoveRight);
        InputComponent->BindAxis("LookUp", this, &APlayerCharController::LookUp);
        InputComponent->BindAxis("LookRight", this, &APlayerCharController::LookRight);

        InputComponent->BindAction("Attack", IE_Pressed, this, &APlayerCharController::DoAttack);
        InputComponent->BindAction("Roll", IE_Pressed, this, &APlayerCharController::DoRoll);
        InputComponent->BindAction("Jump", IE_Pressed, this, &APlayerCharController::DoJump);
        InputComponent->BindAction("Run", IE_Pressed, this, &APlayerCharController::DoRun);
        InputComponent->BindAction("Run", IE_Released, this, &APlayerCharController::DoWalk);

        InputComponent->BindAction("ChangeMeshSkin", IE_Pressed, this, &APlayerCharController::DoChangeMeshSkin);
        InputComponent->BindAction("ChangeChestSkin", IE_Pressed, this, &APlayerCharController::DoChangeChestSkin);
        InputComponent->BindAction("ChangeShieldSkin", IE_Pressed, this, &APlayerCharController::DoChangeShieldSkin);
        InputComponent->BindAction("ChangeSwordSkin", IE_Pressed, this, &APlayerCharController::DoChangeSwordSkin);
        InputComponent->BindAction("ChangeAllSkin", IE_Pressed, this, &APlayerCharController::DoChangeAllSkin);

        // === ПАУЗА НА ESC ===
        InputComponent->BindAction("Pause", IE_Pressed, this, &APlayerCharController::TogglePause);
    }
}

// === ВСЁ ДВИЖЕНИЕ И ДЕЙСТВИЯ (оставил как было) ===
void APlayerCharController::MoveForward(float val)
{
    if (APlayerChar* PlayerChar = Cast<APlayerChar>(GetPawn()))
    {
        PlayerChar->MoveForward(val);
    }
}

void APlayerCharController::MoveRight(float val)
{
    if (APlayerChar* PlayerChar = Cast<APlayerChar>(GetPawn()))
    {
        PlayerChar->MoveRight(val);
    }
}

void APlayerCharController::LookUp(float val) { AddPitchInput(val); }
void APlayerCharController::LookRight(float val) { AddYawInput(val); }

void APlayerCharController::DoJump() { if (APlayerChar* PC = Cast<APlayerChar>(GetPawn())) PC->DoJump(); }
void APlayerCharController::DoAttack() { if (APlayerChar* PC = Cast<APlayerChar>(GetPawn())) PC->DoAttack(); }
void APlayerCharController::DoRoll() { if (APlayerChar* PC = Cast<APlayerChar>(GetPawn())) PC->DoRoll(); }

void APlayerCharController::DoRun()
{
    if (APlayerChar* PC = Cast<APlayerChar>(GetPawn()))
    {
        PC->GetCharacterMovement()->MaxWalkSpeed += 500.f;
        PC->CameraComp->AddOrUpdateBlendable(post, 0.02f);
    }
}

void APlayerCharController::DoWalk()
{
    if (APlayerChar* PC = Cast<APlayerChar>(GetPawn()))
    {
        PC->GetCharacterMovement()->MaxWalkSpeed -= 500.f;
        PC->CameraComp->RemoveBlendable(post);
    }
}

void APlayerCharController::DoChangeMeshSkin() { if (APlayerChar* PC = Cast<APlayerChar>(GetPawn())) PC->ChangeMeshSkin(); }
void APlayerCharController::DoChangeChestSkin() { if (APlayerChar* PC = Cast<APlayerChar>(GetPawn())) PC->ChangeChestSkin(); }
void APlayerCharController::DoChangeShieldSkin() { if (APlayerChar* PC = Cast<APlayerChar>(GetPawn())) PC->ChangeShieldSkin(); }
void APlayerCharController::DoChangeSwordSkin() { if (APlayerChar* PC = Cast<APlayerChar>(GetPawn())) PC->ChangeSwordSkin(); }
void APlayerCharController::DoChangeAllSkin() { if (APlayerChar* PC = Cast<APlayerChar>(GetPawn())) PC->ChangeAllSkin(); }

void APlayerCharController::TogglePause()
{

    if (GetWorld()->IsPaused() && !bIsPaused) return;
    if (bIsPaused)
    {
        // === ВОЗВРАЩАЕМ ПОЛНОЕ УПРАВЛЕНИЕ ИГРОКУ ===
        SetPause(false);

        if (CurrentPauseWidget)
        {
            CurrentPauseWidget->RemoveFromParent();
            CurrentPauseWidget = nullptr;
        }

        bIsPaused = false;
        bShowMouseCursor = false;

        // ← ЭТИ ДВЕ СТРОКИ — САМОЕ ГЛАВНОЕ!
        SetIgnoreMoveInput(false);
        SetIgnoreLookInput(false);

        // ← И ЭТА СТРОКА — ПОЛНОЕ ВОЗВРАЩЕНИЕ УПРАВЛЕНИЯ
        FInputModeGameOnly GameMode;
        SetInputMode(GameMode);
    }
    else if (PauseMenuWidgetClass)
    {
        // === ОТКРЫВАЕМ ПАУЗУ ===
        CurrentPauseWidget = CreateWidget<UUserWidget>(this, PauseMenuWidgetClass);
        if (CurrentPauseWidget)
        {
            CurrentPauseWidget->AddToViewport(10);
            SetPause(true);
            bIsPaused = true;
            bShowMouseCursor = true;

            FInputModeUIOnly UIMode;
            UIMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
            SetInputMode(UIMode);
        }
    }
}