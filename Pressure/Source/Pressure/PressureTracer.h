// PRESSURE - the glowing streaks behind bullets and projectiles (2026-12-11).
// Cosmetic and local to each machine: a stretched cube with an additive material, no particle system.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PressureTracer.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/** Numbers shared by the bullet tracer and the projectile trail (pure, tested). */
struct PRESSURE_API FPressureTracerRules
{
	/** A projectile's trail is the distance it covers in this long, kept between the limits (cm). */
	static float TrailLength(float Speed) { return FMath::Clamp(Speed * 0.05f, 40.f, 450.f); }
	/** Opacity of a bullet tracer Age01 of the way through its life: bright, then gone. */
	static float Fade(float Age01) { return FMath::Square(1.f - FMath::Clamp(Age01, 0.f, 1.f)); }
};

UCLASS()
class PRESSURE_API APressureTracer : public AActor
{
	GENERATED_BODY()

public:
	APressureTracer();

	/** A streak from Start to End that fades over Life seconds. Thickness in cm. */
	static void Spawn(UWorld* World, const FVector& Start, const FVector& End, const FLinearColor& Colour, float Thickness, float Life);
	/** A material instance of M_Tracer on this component (or null if the material is missing). */
	static UMaterialInstanceDynamic* Paint(UStaticMeshComponent* Mesh, const FLinearColor& Colour);

	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Paint_;
	float Age = 0.f;
	float Life = 0.15f;
	float Width = 1.f;
};
