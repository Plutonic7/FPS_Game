// PRESSURE - the built-in arsenal: weapon table and power-weapon charges. Pure rules, unit-tested.

#pragma once

#include "CoreMinimal.h"
#include "PressureArsenal.generated.h"

/**
 *  Every attack in the game. The first seven keep their old values (the Assault Rifle took the Saw's, 2026-12-16); Shoto (V)
 *  and Grapple (Q) use no slot but are attacks for the combo. New weapons go on the end, before Count.
 */
UENUM(BlueprintType)
enum class EPressureWeapon : uint8
{
	AssaultRifle, HandCannon, Shotgun, SuperShotgun, Nailgun, RocketArm, Railcannon,
	Knives, ChainWhip, FlameArm, Axe, Coin, Greatsword, Shoto, Grapple, LightningGun,
	GrenadeLauncher, StakeGun, ReactorOrb, TrickCleaver, // 2026-12-16: Quake's grenades, Painkiller's stakes, DOOM's BFG, Bloodborne's trick weapons
	Count UMETA(Hidden)
};

/** Beam: held down, it traces every Interval like a short hitscan, but counts as a combo hit only every BeamHitEvery seconds. */
enum class EPressureFireMode : uint8 { Melee, Hitscan, Projectile, Burst, Axe, Coin, Harpoon, Dash, None, Beam };

struct FPressureWeaponSpec
{
	const TCHAR* Name;
	const TCHAR* Short;
	EPressureFireMode Mode;
	int32 Pellets;         // pellets per blast, or nails per burst
	float SpreadDeg;       // cone half angle
	float Interval;        // seconds between shots
	float Range;           // cm
	bool bPierces;
	bool bPerPress;        // one shot per click
	int32 MaxCharges;      // 0 = unlimited
	float ChargeUpTime;    // seconds held before the shot leaves
	float SelfSplash;      // damage your own blast does to you (before the 1/4 scale)
	float SplashRadius;
	float ProjectileSpeed; // cm/s
	float DamageScale = 1.f; // of the rank's damage per hit: fast-firing guns deal less per shot
	float ComboScale = 1.f;  // of a hit's combo points: fast-firing guns charge the meter less per hit
};

struct PRESSURE_API FPressureArsenalRules
{
	static constexpr float SwitchTime = 0.2f;
	/**
	 * The pullout: each weapon has its own draw motion, like a knife flick or a heavy drop, easing out with a small overshoot.
	 * It plays over PulloutTime (longer than SwitchTime, so the flourish reads); firing is allowed from FireAllowedAfter as before.
	 */
	static constexpr float PulloutTime = 0.45f;
	/** Where the weapon starts relative to rest (From, cm), how it is turned (Tilt, degrees), how many extra turns it spins on
	 *  its long axis (Roll) and end over end (Flip), and how springy it settles (Overshoot, ~0.8 slow to ~2.2 snappy). */
	struct FPulloutStyle { FVector From; FRotator Tilt; float RollTurns; float FlipTurns; float Overshoot; };
	/** What the combo feed shouts when this weapon lands a hit: a plain verb at low rank, a nastier one once the combo is hot (rank 2+). */
	static const TCHAR* HitWord(EPressureWeapon W, int32 Rank)
	{
		static const TCHAR* Plain[] = { TEXT("RIDDLED"), TEXT("SHOT DOWN"), TEXT("BLASTED"), TEXT("OBLITERATED"), TEXT("NAILED"), TEXT("DETONATED"), TEXT("PIERCED"),
			TEXT("SHREDDED"), TEXT("LASHED"), TEXT("SCORCHED"), TEXT("CLEAVED"), TEXT("BANKED"), TEXT("CARVED"), TEXT("SLICED"), TEXT("HOOKED"), TEXT("SHOCKED"),
			TEXT("BOMBED"), TEXT("STAKED"), TEXT("IRRADIATED"), TEXT("HACKED") };
		static const TCHAR* Hot[] = { TEXT("SWISS CHEESED"), TEXT("GUNNED DOWN"), TEXT("POINT BLANK"), TEXT("ANNIHILATED"), TEXT("PINNED TO THE WALL"), TEXT("VAPORIZED"), TEXT("SKEWERED"),
			TEXT("BUTCHERED"), TEXT("FLAYED"), TEXT("INCINERATED"), TEXT("SPLIT OPEN"), TEXT("JACKPOT"), TEXT("CUT IN TWO"), TEXT("OPENED UP"), TEXT("YANKED"), TEXT("FRIED"),
			TEXT("BLOWN APART"), TEXT("IMPALED"), TEXT("MELTED DOWN"), TEXT("CARVED UP") };
		static_assert(UE_ARRAY_COUNT(Plain) == static_cast<int32>(EPressureWeapon::Count) && UE_ARRAY_COUNT(Hot) == UE_ARRAY_COUNT(Plain), "one word per weapon");
		const int32 I = FMath::Min(static_cast<int32>(W), static_cast<int32>(EPressureWeapon::Count) - 1);
		return Rank >= 2 ? Hot[I] : Plain[I];
	}
	struct FPulloutPose { FVector Offset; FRotator Rotation; };
	/** How a weapon rests in your view, on top of the pullout and firing motion. Blades (2026-12-17) are held in the longsword's
	 *  vom Tag, "from the roof": the fist low at the side, the blade up and leaning back toward the shoulder with the edge
	 *  forward, so little of the screen is covered and every swing starts from a wind-up. A pitch past 90 leans the blade back
	 *  (the models run along X with the edge on -Z, so the edge then faces forward); a swing's pitch adds to it, so a chop
	 *  goes from over the shoulder down to the front. The greatsword is the same in both hands, its flat edges turned to
	 *  front and back. The Shoto has no held pose: it stays in its sheath until V draws it. */
	static FPulloutPose HeldPose(EPressureWeapon W)
	{
		switch (W)
		{
		case EPressureWeapon::Coin:         return { FVector(-8.f, -6.f, 9.f), FRotator::ZeroRotator }; // raised and drawn in, so the coin on the finger is in view
		case EPressureWeapon::ChainWhip:    return { FVector(0.f, -4.f, 4.f), FRotator::ZeroRotator }; // a little raised and drawn in so the coil in the left hand is in view
		case EPressureWeapon::Greatsword:   return { FVector(4.f, 8.f, 6.f), FRotator(100.f, 0.f, 90.f) };
		case EPressureWeapon::TrickCleaver: return { FVector(6.f, -2.f, 6.f), FRotator(105.f, 0.f, 0.f) };
		case EPressureWeapon::Axe:          return { FVector(6.f, -2.f, 6.f), FRotator(100.f, 0.f, 0.f) };
		default:                            return { FVector::ZeroVector, FRotator::ZeroRotator };
		}
	}
	/** Size of the weapon in your own view, as a fraction of its model (2026-12-17). The Ashen Forge models are true to life,
	 *  which fills the screen at 55 cm from the eye for the bulkier guns; other players still see them at full size. */
	static float ViewScale(EPressureWeapon W)
	{
		switch (W)
		{
		case EPressureWeapon::AssaultRifle:    return 0.6f;
		case EPressureWeapon::LightningGun:    return 0.45f;
		case EPressureWeapon::GrenadeLauncher: return 0.45f;
		case EPressureWeapon::RocketArm:       return 0.55f;
		case EPressureWeapon::StakeGun:        return 0.6f;
		case EPressureWeapon::ReactorOrb:      return 0.5f;
		case EPressureWeapon::Greatsword:      return 0.7f;  // stood up beside the view, its full 1.3 m would reach far over your head
		case EPressureWeapon::Coin:            return 0.45f; // the model is an 8 cm medallion; a coin a little bigger than a real one still reads on the finger
		default:                               return 1.f;
		}
	}
	/** Where the holding fist closes, in the model's own space (cm, X forward, Z up), measured from each Ashen Forge model's
	 *  AF_Grip handle (2026-12-17): the middle of a pistol grip (re-measured 2026-12-18, so the palm and wrist clear the receiver and stock), under the wrist of a stock, or along a haft. Used by your own
	 *  view and by the body others see, so the weapon is held the same way in both. */
	static FVector GripPoint(EPressureWeapon W)
	{
		switch (W)
		{
		case EPressureWeapon::AssaultRifle:    return FVector(-5.f, 0.f, -6.f);
		case EPressureWeapon::HandCannon:      return FVector(-5.f, 0.f, -5.f);
		case EPressureWeapon::Shotgun:         return FVector(-6.f, 0.f, -2.f);  // under the wrist of the stock, fingers round it
		case EPressureWeapon::SuperShotgun:    return FVector(-6.f, 0.f, -3.f);
		case EPressureWeapon::Nailgun:         return FVector(-5.f, 0.f, -5.f);
		case EPressureWeapon::Railcannon:      return FVector(-9.f, 0.f, -5.f);
		case EPressureWeapon::Knives:          return FVector(1.f, 0.f, 0.f);
		case EPressureWeapon::ChainWhip:       return FVector(-4.f, 0.f, 0.f); // by the handle, toward the pommel, leaving the coil clear
		case EPressureWeapon::Greatsword:      return FVector(3.5f, 0.f, 0.f); // under the guard; the other fist below it
		case EPressureWeapon::Shoto:           return FVector(-3.f, 0.f, 0.f);
		case EPressureWeapon::TrickCleaver:    return FVector(-3.f, 0.f, 0.f); // mid-handle, below the blade (starts at +7)
		case EPressureWeapon::Axe:             return FVector(3.f, 0.f, 0.f);  // low on the haft, just above the pommel knob, for reach
		case EPressureWeapon::LightningGun:    return FVector(-3.f, 0.f, -5.f);
		case EPressureWeapon::GrenadeLauncher: return FVector(-7.f, 0.f, -8.f);
		case EPressureWeapon::StakeGun:        return FVector(-5.f, 0.f, -6.f);
		case EPressureWeapon::ReactorOrb:      return FVector(-7.f, 0.f, -9.f);
		default:                               return FVector::ZeroVector; // Coin, Grapple, and the arm-mounted RocketArm / FlameArm
		}
	}
	/** Two-handed weapons: where the other fist closes, under the barrel or lower on the grip (model space, cm). */
	static FVector SupportPoint(EPressureWeapon W)
	{
		switch (W)
		{
		case EPressureWeapon::SuperShotgun: return FVector(16.f, 0.f, -5.f);
		case EPressureWeapon::Railcannon:   return FVector(18.f, 0.f, 3.f);
		case EPressureWeapon::StakeGun:     return FVector(16.f, 0.f, -6.f);
		case EPressureWeapon::ReactorOrb:   return FVector(16.f, 0.f, -14.f);
		case EPressureWeapon::Greatsword:   return FVector(-4.5f, 0.f, 0.f);
		default:                            return FVector(12.f, 0.f, 0.f);
		}
	}
	/** How a fist sits on a handle, in the model's own space (2026-12-18): Fwd from the wrist to the knuckles, Across from the index
	 *  knuckle to the little finger's. The hand is turned to match, so the fingers wrap the handle whatever the arm does. */
	struct FGripFrame
	{
		FVector Fwd;
		FVector Across;
	};
	/** The holding hand. A pistol grip: index finger at the top by the trigger, little finger at the bottom, knuckles forward round
	 *  the front of the grip. A blade or haft (along X, edge on -Z): a hammer grip with the index finger at the guard and the knuckles
	 *  lined up with the edge, as a sword is gripped. The sickle: the knuckles toward the blade, as a hammer is held toward its head. */
	static FGripFrame GripFrame(EPressureWeapon W)
	{
		switch (W)
		{
		case EPressureWeapon::Greatsword:
		case EPressureWeapon::TrickCleaver:
		case EPressureWeapon::Axe:
		case EPressureWeapon::Shoto:     return { FVector(0.f, 0.f, -1.f), FVector(-1.f, 0.f, 0.f) };
		case EPressureWeapon::ChainWhip: return { FVector(0.f, 0.f, 1.f), FVector(-1.f, 0.f, 0.f) };
		default:                         return { FVector(1.f, 0.f, 0.1f), FVector(-0.15f, 0.f, -1.f) };
		}
	}
	/** The other hand on a two-handed weapon: below the first on a sword's handle (the same grip), or under the barrel with the palm up
	 *  and the fingers round the far side of a gun. */
	static FGripFrame SupportFrame(EPressureWeapon W)
	{
		if (W == EPressureWeapon::Greatsword) { return GripFrame(W); }
		return { FVector(0.2f, 1.f, 0.25f), FVector(-1.f, 0.f, 0.f) };
	}
	/** On the body others see: where the holding fist is, from the holding shoulder, in the aim (cm; X forward, Y out from the body,
	 *  Z up). A gun is held out at chest height, a two-handed one in toward the middle; a blade up at the shoulder (vom Tag); the
	 *  sickle lower, so the chain hand on its coil stays at the chest. */
	static FVector BodyHoldAt(EPressureWeapon W)
	{
		switch (W)
		{
		case EPressureWeapon::Greatsword:   return FVector(26.f, 2.f, -14.f);
		case EPressureWeapon::TrickCleaver:
		case EPressureWeapon::Axe:          return FVector(30.f, 2.f, -12.f);
		case EPressureWeapon::ChainWhip:    return FVector(30.f, -4.f, -30.f);
		case EPressureWeapon::Coin:         return FVector(38.f, -4.f, -16.f);
		// Long stocks (measured: 17-23 cm behind the grip) are held far enough out that the butt meets the chest rather than going into it.
		case EPressureWeapon::AssaultRifle:
		case EPressureWeapon::Shotgun:      return FVector(48.f, 0.f, -18.f);
		case EPressureWeapon::SuperShotgun: return FVector(34.f, -10.f, -14.f);
		case EPressureWeapon::StakeGun:     return FVector(30.f, -10.f, -14.f);
		default:                            return Hand(W) == 0 ? FVector(28.f, -14.f, -14.f) : FVector(36.f, -6.f, -18.f);
		}
	}
	/** In your own view a held blade also leans out to the side of its hand (degrees about the view's forward axis), so it rises
	 *  up the edge of the screen and off its corner rather than through the middle. */
	static float HeldTilt(EPressureWeapon W)
	{
		return W == EPressureWeapon::TrickCleaver || W == EPressureWeapon::Axe || W == EPressureWeapon::Greatsword ? 15.f : 0.f;
	}
	/** How a blade is held on the body others see, turned in the player's aim (2026-12-17): the same vom Tag (or upright sickle) as in
	 *  your own view (HeldPose), instead of pointing it like a gun barrel. Guns, the coin and the Shoto: zero, along the aim. */
	static FRotator BodyHold(EPressureWeapon W)
	{
		switch (W)
		{
		case EPressureWeapon::Greatsword:
		case EPressureWeapon::TrickCleaver:
		case EPressureWeapon::Axe:          return HeldPose(W).Rotation; // the same hold as in your own view
		case EPressureWeapon::ChainWhip:    return FRotator(70.f, 0.f, 180.f); // the sickle upright, blade on top pointing forward (first person keeps its own framing for now)
		default:                            return FRotator::ZeroRotator;
		}
	}
	/** How far the holding fingers close (1 a full fist round a handle). The coin hand is a fist too: the coin-flick grip,
	 *  index finger curled into a ledge and the thumb tucked under it, with the coin lying flat on top. */
	static float GripCurl(EPressureWeapon W) { return 1.f; }
	/** The coin (2026-12-17). It rests flat on the curled index finger, CoinSeat cm above the middle of the fist. A click flicks it:
	 *  the thumb strikes its near edge so it tumbles end over end, rises and drops back onto the finger CoinAirTime later
	 *  (the window to shoot or parry it). A real toss tumbles 20+ times a second, too fast to read at 60 fps, so it turns
	 *  CoinFlips times over the flight, a whole number so it lands flat, and wobbles a little like a real coin. */
	static constexpr float CoinAirTime = 1.f;
	static constexpr float CoinSeat = 3.5f;
	static constexpr float CoinRise = 16.f;  // cm above the hand at the top of the toss: kept in view
	static constexpr int32 CoinFlips = 5;
	/** The coin's flight at T (0..1 of CoinAirTime), from where it rests: Offset in the view (cm, X forward, Y toward the
	 *  middle of the screen for Side 1, Z up) and Spin, its end-over-end turn about the side axis in degrees. */
	static FPulloutPose CoinToss(float T, float Side)
	{
		const float A = FMath::Clamp(T, 0.f, 1.f);
		const float Arc = 4.f * A * (1.f - A); // a thrown body's parabola: 0 at the flick and the catch, 1 at the top
		FPulloutPose Out;
		Out.Offset = FVector(2.f * Arc, -3.f * Side * Arc, CoinRise * Arc);
		// Fast off the thumb, easing as it comes down onto the finger; a whole number of turns, so it lands flat.
		const float Turn = 1.f - FMath::Pow(1.f - A, 1.3f);
		Out.Rotation = FRotator(-360.f * CoinFlips * Turn, 0.f, 10.f * FMath::Sin(A * 3.f * PI) * Arc); // pitch: the tumble; roll: the wobble
		return Out;
	}
	static FPulloutStyle PulloutStyle(EPressureWeapon W)
	{
		static const FPulloutStyle Styles[] = {
			{ {-20, 25, -50}, {-50, -20, 0}, 0.f, 0.f, 1.8f },   // AssaultRifle: brought up from the hip and shouldered
			{ {-20, 20, -45}, {-60, 0, 15}, 0.f, 1.f, 1.5f },    // HandCannon: a gunslinger twirl
			{ {-25, 15, -55}, {-80, 0, 0}, 0.f, 0.f, 2.2f },     // Shotgun: cocked up with a kick
			{ {-30, 25, -60}, {-90, 10, 0}, 0.f, 0.f, 2.2f },    // SuperShotgun: heavier cock and kick
			{ {-15, 30, -40}, {-30, -40, 30}, 0.f, 0.f, 1.5f },  // Nailgun: swung in from the right
			{ {-10, 0, 60}, {60, 0, 0}, 0.f, 0.f, 2.2f },        // RocketArm: dropped from above, bounces
			{ {-40, 0, -20}, {0, -50, 0}, 0.f, 0.f, 0.8f },      // Railcannon: a slow, smooth slide in
			{ {-10, 15, -55}, {-30, 0, 0}, 2.f, 0.f, 1.5f },     // Knives: two quick flicks
			{ {-10, 60, -20}, {0, -90, 0}, 0.f, 0.f, 2.0f },     // ChainWhip: whipped in from the side
			{ {-10, 10, 50}, {50, 0, -30}, 0.f, 0.f, 1.5f },     // FlameArm: swung down from above
			{ {-20, 30, -30}, {0, 0, 0}, 0.f, 0.5f, 1.8f },      // Axe: half flip up into the hand
			{ {0, 10, -60}, {0, 0, 0}, 0.f, 2.f, 1.0f },         // Coin: tossed up, spinning
			{ {-40, 50, -50}, {-20, -70, 40}, 0.25f, 0.f, 1.5f },// Greatsword: a wide sweep
			{ {-10, 15, -50}, {0, -30, 0}, 1.f, 0.f, 1.5f },     // Shoto: a quick flick
			{ {0, 40, -30}, {0, -60, 0}, 0.5f, 0.f, 1.8f },      // Grapple: thrown in with a half turn
			{ {-25, 0, -55}, {-70, 0, 0}, 0.f, 0.f, 1.2f },      // LightningGun: hoisted up from below, heavy
			{ {-15, 20, -50}, {-60, 0, -20}, 0.f, 0.f, 2.0f },   // GrenadeLauncher: snapped shut, a hard click
			{ {-30, 10, -45}, {-40, -15, 0}, 0.f, 0.f, 1.6f },   // StakeGun: levered up, a stake slid in
			{ {-20, 0, -65}, {-50, 0, 0}, 0.f, 0.f, 0.9f },      // ReactorOrb: heaved up, slow and heavy
			{ {-15, 35, -40}, {0, -40, 45}, 0.75f, 0.f, 1.8f },  // TrickCleaver: spun up into a reverse grip, then flipped forward
		};
		static_assert(UE_ARRAY_COUNT(Styles) == static_cast<int32>(EPressureWeapon::Count), "one style per attack");
		return Styles[FMath::Min<int32>(static_cast<int32>(W), static_cast<int32>(EPressureWeapon::Count) - 1)];
	}
	/** 0 at the start of the draw, 1 once settled; overshoots a little past 1 on the way. Alpha 0..1. */
	static float PulloutEase(float Alpha, float Overshoot)
	{
		const float T = FMath::Clamp(Alpha, 0.f, 1.f) - 1.f;
		return 1.f + (Overshoot + 1.f) * T * T * T + Overshoot * T * T;
	}
	/** The weapon's offset and rotation (relative to its rest pose) Alpha of the way through its pullout. Zero at Alpha 1. */
	static FPulloutPose PulloutPose(EPressureWeapon W, float Alpha)
	{
		const FPulloutStyle S = PulloutStyle(W);
		const float Left = 1.f - PulloutEase(Alpha, S.Overshoot);
		return { S.From * Left, FRotator(S.Tilt.Pitch * Left - 360.f * S.FlipTurns * Left, S.Tilt.Yaw * Left, S.Tilt.Roll * Left + 360.f * S.RollTurns * Left) };
	}
	/** One point on a firing swing: at T (0..1) the weapon is Off cm and Rot degrees from its rest pose. */
	struct FFireKey { float T; FVector Off; FRotator Rot; };
	static TArrayView<const FFireKey> FireKeys(EPressureWeapon W, int32 Variant = 0)
	{
		// The whip's three-hit string: 0 a right swing, 1 a left swing, 2 a backhand that rises across the body.
		static const FFireKey WhipLeft[] = { {0.f, {0, 0, 0}, {0, 0, 0}}, {0.22f, {-15, -45, 30}, {25, 60, -35}}, {0.45f, {50, 10, 5}, {-10, -25, 35}},
			{0.65f, {65, 50, -10}, {0, -70, 50}}, {1.f, {0, 0, 0}, {0, 0, 0}} };
		static const FFireKey WhipBackhand[] = { {0.f, {0, 0, 0}, {0, 0, 0}}, {0.22f, {-15, -40, -25}, {-20, 55, -50}}, {0.45f, {50, 5, 10}, {10, -20, 40}},
			{0.65f, {70, 55, 45}, {30, -60, 70}}, {1.f, {0, 0, 0}, {0, 0, 0}} };
		if (W == EPressureWeapon::ChainWhip && Variant == 1) { return WhipLeft; }
		if (W == EPressureWeapon::ChainWhip && Variant == 2) { return WhipBackhand; }
		static const FFireKey Whip[] = { {0.f, {0, 0, 0}, {0, 0, 0}}, {0.22f, {-15, 45, 30}, {25, -60, 35}}, {0.45f, {50, -10, 5}, {-10, 25, -35}},
			{0.65f, {65, -50, -10}, {0, 70, -50}}, {1.f, {0, 0, 0}, {0, 0, 0}} };                    // a flail: wound up high, cracked out, swept across
		static const FFireKey Slash[] = { {0.f, {0, 0, 0}, {0, 0, 0}}, {0.25f, {-10, 35, 15}, {10, -45, 25}}, {0.5f, {40, -30, -5}, {-5, 60, -40}},
			{1.f, {0, 0, 0}, {0, 0, 0}} };                                                           // Shoto: a cross-body cut
		static const FFireKey Lunge[] = { {0.f, {0, 0, 0}, {0, 0, 0}}, {0.36f, {-35, 18, 32}, {38, 22, -15}}, {0.46f, {-40, 20, 36}, {44, 26, -18}},
			{0.62f, {95, -45, -50}, {-105, 70, 20}}, {0.82f, {70, -35, -40}, {-80, 55, 15}}, {1.f, {0, 0, 0}, {0, 0, 0}} };   // Greatsword: heaved up and back, a beat of weight, then slammed down across and held in the cut
		static const FFireKey Chop[] = { {0.f, {0, 0, 0}, {0, 0, 0}}, {0.3f, {-10, 10, 45}, {60, 0, 0}}, {0.55f, {40, 0, -25}, {-55, 0, 0}},
			{1.f, {0, 0, 0}, {0, 0, 0}} };                                                           // Axe: raised, then brought down
		static const FFireKey Flick[] = { {0.f, {0, 0, 0}, {0, 0, 0}}, {0.3f, {-8, 10, -5}, {5, 0, 30}}, {0.55f, {25, 0, 5}, {-3, 0, -30}},
			{1.f, {0, 0, 0}, {0, 0, 0}} };                                                           // Knives: a wrist flick
		static const FFireKey Recoil[] = { {0.f, {0, 0, 0}, {0, 0, 0}}, {0.25f, {-6, 0, 1}, {4, 0, 0}}, {1.f, {0, 0, 0}, {0, 0, 0}} };
		static const FFireKey Kick[] = { {0.f, {0, 0, 0}, {0, 0, 0}}, {0.2f, {-14, 0, 4}, {12, 0, 0}}, {1.f, {0, 0, 0}, {0, 0, 0}} }; // heavy launchers buck harder
		// The trick cleaver: a short overhead cleave; the long form's wide flat sweep; and the flip, a snap out and round as it changes form.
		static const FFireKey Cleave[] = { {0.f, {0, 0, 0}, {0, 0, 0}}, {0.28f, {-12, 15, 40}, {55, -10, 15}}, {0.55f, {45, -5, -30}, {-60, 10, -10}},
			{1.f, {0, 0, 0}, {0, 0, 0}} };
		static const FFireKey Sweep[] = { {0.f, {0, 0, 0}, {0, 0, 0}}, {0.3f, {-20, 55, 10}, {5, -75, 20}}, {0.6f, {60, -55, -5}, {-5, 85, -25}},
			{0.8f, {40, -45, -5}, {0, 65, -20}}, {1.f, {0, 0, 0}, {0, 0, 0}} };
		static const FFireKey Flip[] = { {0.f, {0, 0, 0}, {0, 0, 0}}, {0.25f, {-10, 20, -10}, {0, -30, 180}}, {0.5f, {55, 0, 0}, {-20, 0, 360}},
			{1.f, {0, 0, 0}, {0, 0, 0}} };
		if (W == EPressureWeapon::TrickCleaver)
		{
			return Variant == CleaverFlip ? TArrayView<const FFireKey>(Flip) : Variant == CleaverLong ? TArrayView<const FFireKey>(Sweep) : TArrayView<const FFireKey>(Cleave);
		}
		switch (W)
		{
		case EPressureWeapon::ChainWhip:   return Whip;
		case EPressureWeapon::Shoto:       return Slash;
		case EPressureWeapon::Greatsword:  return Lunge;
		case EPressureWeapon::Axe:         return Chop;
		case EPressureWeapon::Knives:      return Flick;
		case EPressureWeapon::GrenadeLauncher:
		case EPressureWeapon::StakeGun:
		case EPressureWeapon::ReactorOrb:  return Kick;
		default:                           return Recoil;
		}
	}
	/** Which hand holds it: -1 left, 1 right, 0 both (heavy weapons are held in two hands, centred). */
	static int32 Hand(EPressureWeapon W)
	{
		switch (W)
		{
		case EPressureWeapon::Knives:        return -1; // thrown from the left (2026-12-12)
		case EPressureWeapon::Greatsword:
		case EPressureWeapon::Railcannon:
		case EPressureWeapon::SuperShotgun:
		case EPressureWeapon::ReactorOrb:
		case EPressureWeapon::StakeGun:      return 0;
		default:                             return 1;
		}
	}
	/** Seconds the firing motion takes. */
	static float FireSwingTime(EPressureWeapon W, int32 Variant = 0)
	{
		switch (W)
		{
		case EPressureWeapon::ChainWhip:   return Variant == 2 ? 0.5f : 0.34f; // quick swings, a longer finisher
		case EPressureWeapon::Axe:         return 0.5f;
		case EPressureWeapon::Shoto:       return 0.32f;
		case EPressureWeapon::Greatsword:  return 0.75f;
		case EPressureWeapon::Knives:      return 0.22f;
		case EPressureWeapon::TrickCleaver: return Variant == CleaverLong ? 0.6f : Variant == CleaverFlip ? 0.4f : 0.32f;
		case EPressureWeapon::GrenadeLauncher:
		case EPressureWeapon::StakeGun:
		case EPressureWeapon::ReactorOrb:  return 0.3f;
		default:                           return 0.14f;
		}
	}
	/** Where the weapon is Alpha (0..1) of the way through its firing motion, relative to rest. Zero at 0 and at 1. */
	static FPulloutPose FireSwingPose(EPressureWeapon W, float Alpha, int32 Variant = 0)
	{
		const TArrayView<const FFireKey> Keys = FireKeys(W, Variant);
		const float A = FMath::Clamp(Alpha, 0.f, 1.f);
		for (int32 i = 0; i + 1 < Keys.Num(); ++i)
		{
			if (A <= Keys[i + 1].T)
			{
				const float F = FMath::SmoothStep(0.f, 1.f, (A - Keys[i].T) / FMath::Max(Keys[i + 1].T - Keys[i].T, KINDA_SMALL_NUMBER));
				return { FMath::Lerp(Keys[i].Off, Keys[i + 1].Off, F),
					FRotator(FMath::Lerp(Keys[i].Rot.Pitch, Keys[i + 1].Rot.Pitch, F), FMath::Lerp(Keys[i].Rot.Yaw, Keys[i + 1].Rot.Yaw, F),
						FMath::Lerp(Keys[i].Rot.Roll, Keys[i + 1].Rot.Roll, F)) };
			}
		}
		return { FVector::ZeroVector, FRotator::ZeroRotator };
	}
	/** F: look the weapon over. Cosmetic; any shot or switch ends it at once. */
	static constexpr float InspectTime = 2.4f;
	/** Where the free hand rests in your view (camera space) when it comes up for an inspect. The crosshair is the line Z = 0. */
	static FVector InspectHandRest() { return FVector(48.f, -22.f, -15.f); }
	/** The kusarigama's 30-link chain in the weapon mesh's space (cm; Blender's Y mirrored): 8 links from the pommel to a coil, 16 in the coil held loosely
	 *  in the left hand, 6 hanging to the ball. Repeats kusa_chain_points() in ArtSource/Weapons/build_weapon_blockouts.py: keep the two in step. */
	enum { KusaConnector = 8, KusaCoil = 16, KusaHang = 6 };
	static_assert(KusaConnector + KusaCoil + KusaHang == 30, "the kusarigama chain is 30 links");
	static FVector KusaPommel() { return FVector(-13.5f, 0.f, -1.2f); }
	/** The kusarigama at rest in your view (2026-12-17), put together from its pieces: where the right fist is (camera space), how the
	 *  weapon stands in it (handle near upright, the sickle blade forward and turned a little in), where the sickle head sits on the
	 *  handle (mesh space, from the full model), the left fist holding the chain low, and how far the ball hangs under it. */
	static FVector KusaRestFist() { return FVector(52.f, 20.f, -19.f); }
	static FRotator KusaRestTurn() { return FRotator(80.f, -25.f, 180.f); }
	static FVector KusaSickleSeat() { return FVector(26.f, -6.1f, 0.f); } // beside the handle's end cap, as in the full model
	static FVector KusaRestChainHand() { return FVector(46.f, 2.f, -16.f); }
	static constexpr float KusaRestHang = 9.f;
	static FVector KusaCoilCentre() { return FVector(20.f, -8.f, -7.f); }
	static FVector KusaCoilLink(int32 K)
	{
		const float Theta = HALF_PI + K * 2.8f / 6.f; // 2.8 cm between links round a 6 cm radius
		const FVector C = KusaCoilCentre();
		return FVector(C.X - 1.f + 4.f * K / (KusaCoil - 1), C.Y - 6.f * FMath::Cos(Theta), C.Z + 6.f * FMath::Sin(Theta));
	}
	/** The kusarigama's ball: how high above the free hand it is tossed at most. Kept under the crosshair (user, 2026-12-12). */
	static constexpr float InspectBallApex = 10.f; // 8 -> 9.2 -> 10 (Quinn 2026-12-13)
	static constexpr float InspectBallSeat = 4.f; // resting on the palm
	struct FInspectPose
	{
		FVector Offset = FVector::ZeroVector;      // the weapon, added to its rest pose like FireSwingPose
		FRotator Rotation = FRotator::ZeroRotator;
		float Hand = 0.f;                          // 0..1: the free hand is up (0 = out of view)
		FVector HandOffset = FVector::ZeroVector;  // from InspectHandRest
		float Ball = -1.f;                         // the kusarigama ball's centre above the free hand; below 0 = no ball
		float Lift = 0.f;                          // 0..1: the weapon brought up to the eyes (third person raises the forearm)
	};
	/** The inspect Alpha (0..1) of the way through. Equals rest at 0 and at 1, so an interrupt never pops. */
	static FInspectPose InspectPose(EPressureWeapon W, float Alpha)
	{
		FInspectPose P;
		const float A = FMath::Clamp(Alpha, 0.f, 1.f);
		const float E = FMath::SmoothStep(0.f, 0.15f, A) * (1.f - FMath::SmoothStep(0.85f, 1.f, A)); // in, hold, out
		const float U = FMath::Clamp((A - 0.2f) / 0.6f, 0.f, 1.f);                                    // the middle part
		P.Lift = E;
		switch (W)
		{
		case EPressureWeapon::Knives:
			// A little twirl on the finger: one full turn, then a tilt to show the edge.
			P.Offset = FVector(-4.f, 0.f, 4.f) * E;
			P.Rotation = FRotator(10.f * E, 360.f * FMath::SmoothStep(0.15f, 0.15f + 0.45f / 1.35f, A), 20.f * E * FMath::Sin(PI * U)); // spin 35% quicker
			break;
		case EPressureWeapon::ChainWhip:
		{
			// The free hand tosses the ball up, no higher than the crosshair, and catches it.
			P.Offset = FVector(-4.f, -3.f, -2.f) * E;
			P.Rotation = FRotator(0.f, -12.f * E, 10.f * E);
			P.Hand = E;
			P.HandOffset = FVector(0.f, 14.f, 2.f) * E; // in from the edge, clear of the vitals panel
			const float V = FMath::Clamp((A - 0.3f) / 0.45f, 0.f, 1.f);
			P.Ball = InspectBallSeat + 4.f * InspectBallApex * V * (1.f - V);
			break;
		}
		default:
			// Turn it toward you and roll it over; the free hand comes in to hold the far side.
			P.Offset = FVector(-8.f, -6.f, 6.f) * E;
			P.Rotation = FRotator(8.f * E, -30.f * E, 35.f * E * FMath::Cos(PI * U));
			P.Hand = E;
			P.HandOffset = FVector(4.f, 16.f, 2.f) * E;
			break;
		}
		return P;
	}
	/** Swing commitment: the chain whip slows you while it winds up and while it recovers, not while the cut is live. 1 = full speed. */
	static float SwingSpeedScale(EPressureWeapon W, float Alpha, int32 Variant = 0)
	{
		if (W == EPressureWeapon::TrickCleaver && Variant == CleaverLong && Alpha > 0.f && Alpha < 1.f)
		{
			return 0.8f; // the long form's sweep is heavy: you slow for the whole swing
		}
		if (W != EPressureWeapon::ChainWhip || Alpha <= 0.f || Alpha >= 1.f)
		{
			return 1.f;
		}
		return Alpha < 0.22f ? 0.75f : Alpha < 0.65f ? 1.f : 0.85f; // the same beats as its firing motion (FireKeys)
	}
	/** The whip's string of three: a click within this long of the last swing carries on, otherwise it starts over. */
	static constexpr float WhipComboWindow = 0.9f;
	/** Cooldown after the third swing (the backhand) before the string can start again. */
	static constexpr float WhipFinisherCooldown = 0.8f;
	static int32 NextWhipStep(int32 Previous, float SecondsSince) { return SecondsSince < WhipComboWindow ? (Previous + 1) % 3 : 0; }
	/** How long a landed hit freezes your weapon, in seconds. */
	/** A landed hit freezes your weapon's motion this long: longer for heavier blows (2026-12-17). Variant: the cleaver's form. */
	static float HitStopSeconds(EPressureWeapon W, int32 Variant = 0)
	{
		switch (W)
		{
		case EPressureWeapon::ChainWhip:    return 0.08f;
		case EPressureWeapon::TrickCleaver: return Variant == 1 ? 0.11f : 0.07f; // CleaverLong
		case EPressureWeapon::Greatsword:   return 0.1f;
		case EPressureWeapon::Axe:          return 0.08f;
		case EPressureWeapon::SuperShotgun: return 0.06f;
		case EPressureWeapon::StakeGun:     return 0.07f;
		case EPressureWeapon::Railcannon:   return 0.06f;
		default:                            return 0.f;
		}
	}
	/** The V cut: the blade in your view and the HUD's green slash both last this long, and start together. */
	static constexpr float ShotoSwipeTime = 0.22f;
	static constexpr float ShotoDrawTime = 0.12f;    // the left hand reaches the right hip and draws the blade
	static constexpr float ShotoSheatheTime = 0.16f; // the blade goes back in the right hip and the hand withdraws
	static constexpr float FireAllowedAfter = 0.12f;
	/** The lightning gun's beam deals damage every Interval, but counts as a combo hit only this often (Quinn 2026-12-16). */
	static constexpr float BeamHitEvery = 0.5f;
	/** True when a beam tick at Now should count as a combo hit; LastCounted is the last one that did. */
	static bool BeamCountsHit(float& LastCounted, float Now)
	{
		if (Now - LastCounted < BeamHitEvery - KINDA_SMALL_NUMBER)
		{
			return false;
		}
		LastCounted = Now;
		return true;
	}

	// ---- the 2026-12-16 arsenal: grenade launcher, stake gun, reactor orb, trick cleaver (docs/plans/weapon-roadmap.md)
	/** Grenades fall, bounce off walls and go off after GrenadeFuse, or at once on an enemy. Shooting one in the air with your
	 *  own hitscan sets it off early in a bigger blast: a trick, like the rocket redirect. */
	static constexpr float GrenadeFuse = 1.6f;
	static constexpr float GrenadeBounciness = 0.45f;
	static constexpr float GrenadeGravity = 1.f;
	/** A grenade or reactor orb set off by your own shot blasts this much wider. */
	static constexpr float ShotDetonationRadius = 1.5f;
	/** How close to your aim line your own grenade or orb has to be for a shot to set it off (cm). */
	static constexpr float ShotDetonationReach = 70.f;
	/** The stake knocks its victim back along the shot; with a wall this close behind them, they are pinned to it. */
	static constexpr float StakeKnockback = 900.f;
	static constexpr float StakePinWallDistance = 300.f;
	static constexpr float StakePinTime = 0.7f;
	static bool StakePins(bool bWallBehind, float WallDistance) { return bWallBehind && WallDistance <= StakePinWallDistance; }
	/** The reactor orb arcs to the nearest few enemies around it as it flies, then bursts where it lands. */
	static constexpr float OrbZapEvery = 0.25f;
	static constexpr float OrbZapRange = 700.f;
	static constexpr int32 OrbZapMax = 3;
	static constexpr float OrbZapDamageScale = 0.2f;
	/** Who the orb zaps this pulse: the indices of the nearest OrbZapMax enemies within OrbZapRange, nearest first. */
	static TArray<int32> OrbZapTargets(const FVector& Orb, TArrayView<const FVector> Enemies)
	{
		TArray<int32> In;
		for (int32 i = 0; i < Enemies.Num(); ++i)
		{
			if (FVector::DistSquared(Orb, Enemies[i]) <= FMath::Square(OrbZapRange)) { In.Add(i); }
		}
		In.Sort([&](int32 A, int32 B) { return FVector::DistSquared(Orb, Enemies[A]) < FVector::DistSquared(Orb, Enemies[B]); });
		if (In.Num() > OrbZapMax) { In.SetNum(OrbZapMax); }
		return In;
	}
	/** The trick cleaver's two forms: short is a quick cleave, long a slow, wide sweep. Alt-fire flips between them, and the
	 *  flip itself is an attack in the new form (Bloodborne's trick weapons). */
	static float CleaverReach(bool bLong) { return bLong ? 450.f : 250.f; }
	static float CleaverInterval(bool bLong) { return bLong ? 0.75f : 0.4f; }
	static constexpr float CleaverTransformCooldown = 0.8f;
	static constexpr float CleaverLongDamage = 1.5f; // the long form's sweep hits harder, as it is slower
	/** The shotgun's alt fire (2026-12-17, after ULTRAKILL's core eject): a lobbed core that bursts on whatever it touches, or
	 * after CoreFuse. Shoot it in the air for a 1.5x blast (the Grenade trick, like a grenade). */
	static constexpr float CoreCooldown = 3.f;
	static constexpr float CoreSpeed = 1800.f;
	static constexpr float CoreLift = 0.2f;      // added to the aim's up, so it arcs
	static constexpr float CoreFuse = 1.2f;
	static constexpr float CoreGravity = 1.2f;
	static constexpr float CoreRadius = 260.f;
	static constexpr float CoreSelfSplash = 40.f; // before the 1/4 self scale: a core jump costs about 10
	/** FireKeys / FireSwingTime variants for the cleaver. */
	enum { CleaverShort = 0, CleaverLong = 1, CleaverFlip = 2 };
	static constexpr float DamagePerCharge = 100.f;
	/** A charge comes back this often, so empty weapons recover even without landing damage. */
	static constexpr float ChargeRegenTime = 8.f;

	static const FPressureWeaponSpec& Spec(EPressureWeapon W);
	static constexpr int32 NumSlots = 7;
	/** The next slot (0..6) holding a usable weapon. UsableMask has one bit per EPressureWeapon. */
	static int32 CycleSlot(const EPressureWeapon (&Slots)[NumSlots], int32 From, int32 Dir, uint32 UsableMask)
	{
		for (int32 i = 1; i <= NumSlots; ++i)
		{
			const int32 S = ((From + Dir * i) % NumSlots + NumSlots) % NumSlots;
			if (Slots[S] != EPressureWeapon::Count && (UsableMask & (1u << static_cast<int32>(Slots[S]))))
			{
				return S;
			}
		}
		return From;
	}

	/** Your own rocket: a quarter damage, and it never takes you below 15 health if you had more. */
	static float SelfDamage(float Raw, float CurrentHealth)
	{
		const float Hurt = Raw * 0.25f;
		return CurrentHealth > 15.f ? FMath::Min(Hurt, CurrentHealth - 15.f) : Hurt;
	}

	/** Server rate limit. A shot may arrive half an interval early (network jitter), but early shots don't add up. */
	static bool TakeShot(float& NextShot, float Now, float Interval)
	{
		if (Now < NextShot - Interval * 0.5f)
		{
			return false;
		}
		NextShot = FMath::Max(NextShot, Now) + Interval;
		return true;
	}
};

/** What is on the arm and since when. Switching drops anything that was about to fire. */
struct FPressureSwitchState
{
	EPressureWeapon Weapon = EPressureWeapon::AssaultRifle;
	float StartTime = -100.f;
	bool bChargeUpPending = false;

	void Start(EPressureWeapon W, float Now)
	{
		Weapon = W;
		StartTime = Now;
		bChargeUpPending = false;
	}
	bool CanFire(float Now) const { return Now - StartTime >= FPressureArsenalRules::FireAllowedAfter - KINDA_SMALL_NUMBER; }
};

/** Charges for the power weapons. Starts full; damage dealt and kills refill. */
struct PRESSURE_API FPressureCharges
{
	FPressureCharges() { RefillAll(); }
	int32 Get(EPressureWeapon W) const { return Left[static_cast<int32>(W)]; }
	/** False when a power weapon is empty. Unlimited weapons always succeed. */
	bool TrySpend(EPressureWeapon W);
	void AddDamage(float Dealt);
	/** A kill with the assault rifle (the Saw's perk until 2026-12-16) refills every power weapon. */
	void OnKill(bool bStyleRankSOrHigher, bool bRifleKill);
	void RefillAll();
	/** One more of every power weapon. */
	void AddToAll();
	/** The replicated copy (server -> owner). */
	void Set(EPressureWeapon W, int32 Value) { Left[static_cast<int32>(W)] = Value; }

private:
	int32 Left[static_cast<int32>(EPressureWeapon::Count)] = {};
	float DamageBank = 0.f;
};
