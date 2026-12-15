// PRESSURE - how the mannequin's fingers close round a handle. Authored in ArtSource/Characters/Player/build_grip_pose.py (the posed copy in
// Player.blend, preview GripPreview.png); keep these numbers in step with FINGER_DEG and THUMB_FRACTION there.

#pragma once

namespace PressureGripPose
{
	/** Degrees at joints 01, 02, 03 of the index, middle, ring and pinky for a closed grip round the kusarigama's 5 cm handle. */
	constexpr float FingerDeg[3] = { 50.f, 55.f, 40.f };
	/** Thumb joints 01..03: the share of the way each segment turns to point at the middle finger's middle joint. */
	constexpr float ThumbShare[3] = { 0.35f, 0.5f, 0.5f };
}
