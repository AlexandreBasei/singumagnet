// Copyright Epic Games, Inc. All Rights Reserved.


#include "SinguMagnetPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "SinguMagnetCameraManager.h"
#include "Blueprint/UserWidget.h"
#include "SinguMagnet.h"
#include "Widgets/Input/SVirtualJoystick.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/Character.h"

ASinguMagnetPlayerController::ASinguMagnetPlayerController()
{
	// set the player camera manager class
	PlayerCameraManagerClass = ASinguMagnetCameraManager::StaticClass();

	// Enable Tick
	PrimaryActorTick.bCanEverTick = true;
}

void ASinguMagnetPlayerController::BeginPlay()
{
	Super::BeginPlay();

	
	// only spawn touch controls on local player controllers
	if (ShouldUseTouchControls() && IsLocalPlayerController())
	{
		// spawn the mobile controls widget
		MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

		if (MobileControlsWidget)
		{
			// add the controls to the player screen
			MobileControlsWidget->AddToPlayerScreen(0);

		} else {

			UE_LOG(LogSinguMagnet, Error, TEXT("Could not spawn mobile controls widget."));

		}

	}
}

void ASinguMagnetPlayerController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Mettre à jour le déplacement si actif
	if (bIsMovingToTarget)
	{
		UpdateMovementToTarget(DeltaTime);
	}
}

void ASinguMagnetPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{

		// Add Input Mapping Context
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}

			// only add these IMCs if we're not using mobile touch input
			if (!ShouldUseTouchControls())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
				}
			}
		}
	}
}

bool ASinguMagnetPlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}

void ASinguMagnetPlayerController::UpdateMovementToTarget(float DeltaTime)
{
	APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn) 
	{
		bIsMovingToTarget = false;
		return;
	}

	//Calculer la distance totale
	float TotalDistance = FVector::Dist(MovementStartLocation, MovementTargetLocation);

	if (TotalDistance < 1.0f) {
		//Déjà a destination
		ControlledPawn->SetActorLocation(MovementTargetLocation);
		bIsMovingToTarget = false;
		return;
	}

	//Calculer la progression (0.0 à 1.0)
	float DeltaAlpha = (TeleportSpeed * DeltaTime) / TotalDistance;
	MovementAlpha += DeltaAlpha;

	if (MovementAlpha >= 1.0f) 
	{
		//Arrivé à destination
		MovementAlpha = 1.0f;
		ControlledPawn->SetActorLocation(MovementTargetLocation);
		bIsMovingToTarget = false;
		//GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Green, TEXT("Destination atteinte !"));
	}

	else 
	{
		//Interpolation linéaire
		FVector NewLocation = FMath::Lerp(MovementStartLocation, MovementTargetLocation, MovementAlpha);
		ControlledPawn->SetActorLocation(NewLocation);
	}
}

void ASinguMagnetPlayerController::MoveToLocation(const FVector& TargetLocation)
{
	APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn) return;

	//Initialiser le déplacement
	MovementStartLocation = ControlledPawn->GetActorLocation();
	MovementTargetLocation = TargetLocation;
	MovementAlpha = 0.0f;
	bIsMovingToTarget = true;

	//GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Cyan, TEXT("Début du déplacement..."));
}

void ASinguMagnetPlayerController::CancelTeleportMovement()
{
	bIsMovingToTarget = false;
	MovementAlpha = 0.0f;
}

// Launch a LineTrace from the Player
void ASinguMagnetPlayerController::PerformRayTraceFromPlayer()
{
	UWorld* World = GetWorld();
	if (!World) return;

	FVector CameraLocation;
	FRotator CameraRotation;
	GetPlayerViewPoint(CameraLocation, CameraRotation);

	FVector Start = CameraLocation;
	FVector End = Start + (CameraRotation.Vector() * 5000.f);

	FHitResult HitResult;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(GetPawn());

	bool bHit = World->LineTraceSingleByChannel(
		HitResult,
		Start,
		End,
		ECC_Visibility,
		QueryParams
	);

	if (bHit)
	{
		AActor* HitActor = HitResult.GetActor();
		if (HitActor)
		{

			// Test du tag
			bool bHasTag = HitActor->ActorHasTag(FName("TeleportPlatform"));

			if (bHasTag)
			{
				//GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green, TEXT("TELEPORTATION !"));

				DrawDebugLine(World, Start, HitResult.ImpactPoint, FColor::Green, false, 2.0f, 0, 2.0f);
				MoveToLocation(HitResult.ImpactPoint);
			}
		}
	}
}