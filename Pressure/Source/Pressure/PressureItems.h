// PRESSURE - items that can be upgraded, and the rules for their first-person "inspect" moment.

#pragma once

#include "CoreMinimal.h"
#include "PressureItems.generated.h"

/** Items with a visible model that can be upgraded or modified. */
UENUM(BlueprintType)
enum class EPressureItem : uint8
{
	Grapple, // wrist launcher on the left forearm
	Yoyo,    // Twin Orbit yoyo in the right hand
	Count UMETA(Hidden)
};

/** Which hand an item is held on (and so which inspect clip shows it). */
enum class EPressureHand : uint8 { Left, Right };

/**
 *  Pure rules for item levels, arms visibility and the inspect animation. No world needed, so they
 *  are unit-tested in Tests/PressureItemsTest.cpp. Level 0 = not owned (no model).
 */
struct PRESSURE_API FPressureItemRules
{
	static constexpr int32 MaxLevel = 3;

	/** Grapple: everyone has it (1). Yoyo: found or fused during a match (0). */
	static int32 StartLevel(EPressureItem Item);

	/** Clamps to 0..MaxLevel. */
	static int32 ClampLevel(int32 Level);

	/** Debug keys: 0 -> 1 (grant), then 1 -> 2 -> 3 -> 1 (never back to unowned). */
	static int32 NextDebugLevel(int32 Current);

	/** Arms are drawn while an inspect plays, or while looking down past Threshold (degrees, negative = down). */
	static bool ShouldShowArms(bool bInspecting, float PitchDegrees, float ThresholdDegrees);

	static EPressureHand InspectHand(EPressureItem Item);

	/** An inspect plays when the item ends up owned at a different level than before, once the pawn is
	 *  ready (begun play). Levels restored right after spawn never play one. */
	static bool ShouldInspect(int32 OldLevel, int32 NewLevel, bool bReady = true);

	/** Object path of the item's mesh at Level, or empty when Level is 0 (not owned). */
	static FString MeshPath(EPressureItem Item, int32 Level);
};
