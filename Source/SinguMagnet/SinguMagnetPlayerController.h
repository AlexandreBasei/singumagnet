// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SinguMagnetPlayerController.generated.h"

class UInputMappingContext;
class UUserWidget;

/**
 *  Simple first person Player Controller
 *  Manages the input mapping context.
 *  Overrides the Player Camera Manager class.
 */
UCLASS(abstract, config="Game")
class SINGUMAGNET_API ASinguMagnetPlayerController : public APlayerController
{
	GENERATED_BODY()
	
public:

	/** Constructor */
	ASinguMagnetPlayerController();

protected:

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> MobileExcludedMappingContexts;

	/** Mobile controls widget to spawn */
	UPROPERTY(EditAnywhere, Category="Input|Touch Controls")
	TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	/** Pointer to the mobile controls widget */
	UPROPERTY()
	TObjectPtr<UUserWidget> MobileControlsWidget;

	/** If true, the player will use UMG touch controls even if not playing on mobile platforms */
	UPROPERTY(EditAnywhere, Config, Category = "Input|Touch Controls")
	bool bForceTouchControls = false;

	/** Vitesse de déplacement vers la cible (unités par seconde) */
	UPROPERTY(EditAnywhere, Category = "Movement")
	float TeleportSpeed = 2000.0f;

	/** Si true, le joueur est en train de se déplacer vers une cible */
	bool bIsMovingToTarget = false;

	/** Position de départ du déplacement */
	FVector MovementStartLocation;

	/** Position cible du déplacement */
	FVector MovementTargetLocation;

	/** Progression actuelle du déplacement (0.0 à 1.0) */
	float MovementAlpha = 0.0f;

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Called every frame */
	virtual void Tick(float DeltaTime) override;

	/** Input mapping context setup */
	virtual void SetupInputComponent() override;

	/** Returns true if the player should use UMG touch controls */
	bool ShouldUseTouchControls() const;

	/** Déplace le joueur vers la cible de façon linéaire */
	void UpdateMovementToTarget(float DeltaTime);

public:

	UFUNCTION(BlueprintCallable, Category = "RayTrace")
	void PerformRayTraceFromPlayer();

	/** Démarre le déplacement linéaire vers une position cible */
	UFUNCTION(BlueprintCallable, Category = "Teleportation")
	void MoveToLocation(const FVector& TargetLocation);

	/** Annule le déplacement en cours */
	UFUNCTION(BlueprintCallable, Category = "Teleportation")
	void CancelTeleportMovement();
};
