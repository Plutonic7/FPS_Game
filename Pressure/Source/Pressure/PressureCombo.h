// PRESSURE - the movement/strike combo and its D..S rank. Pure rules, unit-tested (Tests/PressureComboTest.cpp).

#pragma once

#include "CoreMinimal.h"

enum class EPressureMove : uint8 { Jump, DoubleJump, Dash, Slide, WallRun, Grapple, Mantle, Bar, Punch, Yoyo, Count };

/**
 *  A chain stays alive for Timeout seconds after the last move. Repeating a move is worth less each
 *  time, and the rank is capped by variety: basic moves (jump, dash) alone never leave D. Linking two
 *  moves tightly (mantle into slide, wall run into jump...) pays a bonus and unlocks higher ranks.
 */
struct FPressureCombo
{
	static constexpr double Timeout = 3.3;
	static constexpr int32 FeedLength = 6;

	struct FEntry
	{
		FString Name;
		int32 Points = 0;
		EPressureMove Move = EPressureMove::Jump;
		bool bLink = false;
		double Time = 0.0;
	};

	TArray<FEntry> Feed; // newest first
	int32 Score = 0;

	bool IsLive(double Now) const { return Feed.Num() > 0 && Now - LastActivity < Timeout; }
	double IdleTime(double Now) const { return Now - LastActivity; }
	float Multiplier() const { return 1.f + 0.25f * LinkCounts.Num(); }

	void Reset()
	{
		Feed.Reset();
		LinkCounts.Reset();
		Score = 0;
		LastActivity = -100.0;
		for (int32 i = 0; i < Num; ++i) { Counts[i] = 0; LastSeen[i] = -100.0; }
	}

	/** A move started. */
	void Add(EPressureMove Move, double Now, const TCHAR* Name = nullptr)
	{
		if (!IsLive(Now))
		{
			Reset();
		}
		static const TCHAR* Names[Num] = { TEXT("JUMP"), TEXT("DOUBLE JUMP"), TEXT("DASH"), TEXT("SLIDE"), TEXT("WALL RUN"),
			TEXT("GRAPPLE"), TEXT("MANTLE"), TEXT("BAR SWING"), TEXT("PUNCH"), TEXT("YOYO") };
		static const int32 Base[Num] = { 5, 10, 10, 15, 35, 40, 25, 50, 12, 15 };
		const int32 I = static_cast<int32>(Move);
		Push(Name ? Name : Names[I], Base[I] / (1 + Counts[I]), Move, false, Now);
		++Counts[I];

		struct FLink { EPressureMove From, To; double Window; const TCHAR* Name; int32 Points; };
		using E = EPressureMove;
		static const FLink Links[] = {
			{ E::Mantle,  E::Slide,   0.35, TEXT("MANTLE SLIDE"), 90 },
			{ E::WallRun, E::Jump,    0.3,  TEXT("WALL JUMP"),    45 },
			{ E::Slide,   E::Jump,    0.3,  TEXT("SLIDE HOP"),    35 },
			{ E::Dash,    E::Slide,   0.35, TEXT("DASH SLIDE"),   25 },
			{ E::Grapple, E::WallRun, 1.5,  TEXT("HOOK TO WALL"), 80 },
			{ E::WallRun, E::Grapple, 1.0,  TEXT("WALL HOOK"),    80 },
			{ E::Bar,     E::WallRun, 1.5,  TEXT("BAR TO WALL"),  80 },
			{ E::Bar,     E::Mantle,  1.5,  TEXT("BAR TO LEDGE"), 70 },
			{ E::Slide,   E::Punch,   0.5,  TEXT("SLIDE STRIKE"), 40 } };
		for (const FLink& Link : Links)
		{
			if (Link.To == Move && Now - LastSeen[static_cast<int32>(Link.From)] <= Link.Window)
			{
				AddLink(Link.Name, Link.Points, Move, Now);
				break;
			}
		}
		LastSeen[I] = Now;
	}

	/** A bonus for doing something hard. The same link is worth half as much each repeat. */
	void AddLink(const TCHAR* Name, int32 Points, EPressureMove Move, double Now)
	{
		int32& Done = LinkCounts.FindOrAdd(Name);
		Push(Name, Points >> FMath::Min(Done, 8), Move, true, Now);
		++Done;
	}

	/** A move is still going (sliding, wall running...): keeps the chain alive and its link window open. */
	void Hold(EPressureMove Move, double Now)
	{
		if (IsLive(Now))
		{
			LastSeen[static_cast<int32>(Move)] = Now;
			LastActivity = FMath::Max(LastActivity, Now - 0.5);
		}
	}

	/** The feed as the meter shows it: text and whether it is a link; repeats in a row stack as "NAME x2". */
	TArray<TPair<FString, bool>> FeedLines() const
	{
		TArray<TPair<FString, bool>> Lines;
		for (int32 i = 0, Run = 1; i < Feed.Num(); i += Run)
		{
			for (Run = 1; i + Run < Feed.Num() && Feed[i + Run].Name == Feed[i].Name; ++Run) {}
			Lines.Emplace(Run > 1 ? FString::Printf(TEXT("%s x%d"), *Feed[i].Name, Run) : Feed[i].Name, Feed[i].bLink);
		}
		return Lines;
	}

	/** 0 = D, 1 = C, 2 = B, 3 = A, 4 = S. */
	int32 Rank() const
	{
		const float Value = CappedValue();
		return Value >= 600.f ? 4 : Value >= 380.f ? 3 : Value >= 220.f ? 2 : Value >= 90.f ? 1 : 0;
	}

	/** How far the chain is towards S, 0..1. Damage scales with this. */
	float Percent(double Now) const { return IsLive(Now) ? FMath::Min(CappedValue() / 600.f, 1.f) : 0.f; }

	/** The chain's value, held just under the next rank when it lacks the variety for it. */
	float CappedValue() const
	{
		int32 Kinds = 0, SkillKinds = 0;
		for (int32 i = 0; i < Num; ++i)
		{
			Kinds += Counts[i] > 0;
			SkillKinds += Counts[i] > 0 && i > static_cast<int32>(EPressureMove::Dash);
		}
		const int32 L = LinkCounts.Num();
		const int32 Cap = (L >= 3 && Kinds >= 5) ? 4 : (L >= 2 && Kinds >= 4) ? 3 : (L >= 1 && Kinds >= 3) ? 2 : (L >= 1 || SkillKinds >= 2) ? 1 : 0;
		static constexpr float Ceilings[] = { 89.f, 219.f, 379.f, 599.f };
		const float Value = Score * Multiplier();
		return Cap == 4 ? Value : FMath::Min(Value, Ceilings[Cap]);
	}

private:
	static constexpr int32 Num = static_cast<int32>(EPressureMove::Count);

	void Push(const TCHAR* Name, int32 Points, EPressureMove Move, bool bLink, double Now)
	{
		Feed.Insert({ Name, Points, Move, bLink, Now }, 0);
		if (Feed.Num() > FeedLength)
		{
			Feed.SetNum(FeedLength);
		}
		Score += Points;
		LastActivity = Now;
	}

	TMap<FString, int32> LinkCounts;
	int32 Counts[Num] = {};
	double LastSeen[Num] = { -100, -100, -100, -100, -100, -100, -100, -100, -100, -100 };
	double LastActivity = -100.0;
};
