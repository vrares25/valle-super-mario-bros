// Player movement against the tuning values of the implementation plan (section 6.2).
// Every test steps the player at the real fixed step, so the numbers are the ones the game produces.

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "FakeGameContext.h"
#include "PhysicsConfig.h"
#include "Player.h"
#include "TestLevels.h"

namespace
{
	using valle::EInputAction;
	using valle::PhysicsConfig;

	constexpr float Step = PhysicsConfig::StepDuration;
	constexpr int FieldWidth = 120;

	// Long flat ground on rows 13 and 14, player start on column 2 of row 12.
	std::vector<std::string> OpenField()
	{
		return {"..M" + std::string(FieldWidth - 4, '.') + "|", std::string(FieldWidth, '#'),
		        std::string(FieldWidth, '#')};
	}

	// Ground only under columns 0 to 5, then a pit; 40 columns wide.
	std::vector<std::string> Ledge()
	{
		return {"..M" + std::string(36, '.') + "|", "######", "######"};
	}

	using testlevels::MakeTiles;

	// Walks right until the player has just left the ground at the end of the Ledge.
	void WalkOffTheLedge(valle::Player& player, FakeGameContext& context)
	{
		player.SetActionHeld(EInputAction::MoveRight, true);
		for (int step = 0; step < 240 && (step < 12 || player.IsGrounded()); ++step)
		{
			player.Update(Step, context);
		}
	}

	class PlayerTest : public testing::Test
	{
	protected:
		PlayerTest() : context(MakeTiles(OpenField(), FieldWidth)), player(1, {2, 12}, valle::EPlayerForm::Small) {}

		void StepFor(float seconds)
		{
			StepEntityFor(player, seconds, context);
		}

		// Lets the player drop the last fraction of a tile onto the ground.
		void Settle()
		{
			StepFor(0.1f);
			ASSERT_TRUE(player.IsGrounded());
		}

		void Hold(EInputAction action)
		{
			player.SetActionHeld(action, true);
		}

		void Release(EInputAction action)
		{
			player.SetActionHeld(action, false);
		}

		float GetVelocityX() const
		{
			return player.GetBody().velocityX;
		}

		// Jumps (Jump is already held or tapped by the caller) and returns how high the feet rose.
		float MeasureJumpHeight()
		{
			const float startBottom = player.GetBody().GetBottom();
			float highestBottom = startBottom;
			for (int step = 0; step < 240; ++step)
			{
				player.Update(Step, context);
				highestBottom = std::min(highestBottom, player.GetBody().GetBottom());
			}
			return startBottom - highestBottom;
		}

		FakeGameContext context;
		valle::Player player;
	};
} // namespace

TEST_F(PlayerTest, SpawnsCentredOnItsCellWithItsFeetOnTheCellBottom)
{
	EXPECT_FLOAT_EQ(player.GetBody().GetCenterX(), 2.5f);
	EXPECT_FLOAT_EQ(player.GetBody().GetBottom(), 13.f);
	EXPECT_FLOAT_EQ(player.AsEntity().GetWidth(), PhysicsConfig::PlayerWidth);
	EXPECT_FLOAT_EQ(player.AsEntity().GetHeight(), PhysicsConfig::SmallPlayerHeight);
}

TEST_F(PlayerTest, StandsIdleOnTheGround)
{
	Settle();

	EXPECT_EQ(player.GetAction(), valle::EPlayerAction::Idle);
	EXPECT_FLOAT_EQ(player.GetBody().GetBottom(), 13.f);
}

TEST_F(PlayerTest, ReachesWalkSpeedInAboutFourTenthsOfASecond)
{
	Settle();
	Hold(EInputAction::MoveRight);

	StepFor(0.4f);
	EXPECT_GT(GetVelocityX(), 5.f);
	EXPECT_LT(GetVelocityX(), PhysicsConfig::MaxWalkSpeed);

	StepFor(0.05f);
	EXPECT_FLOAT_EQ(GetVelocityX(), PhysicsConfig::MaxWalkSpeed);
	EXPECT_EQ(player.GetAction(), valle::EPlayerAction::Walking);
}

TEST_F(PlayerTest, WalkingNeverExceedsWalkSpeed)
{
	Settle();
	Hold(EInputAction::MoveRight);

	StepFor(2.f);

	EXPECT_FLOAT_EQ(GetVelocityX(), PhysicsConfig::MaxWalkSpeed);
}

TEST_F(PlayerTest, RunningReachesRunSpeed)
{
	Settle();
	Hold(EInputAction::MoveRight);
	Hold(EInputAction::Run);

	StepFor(1.f);

	EXPECT_FLOAT_EQ(GetVelocityX(), PhysicsConfig::MaxRunSpeed);
	EXPECT_EQ(player.GetAction(), valle::EPlayerAction::Running);
}

TEST_F(PlayerTest, ReleasingStopsInAboutAThirdOfASecond)
{
	Settle();
	Hold(EInputAction::MoveRight);
	StepFor(1.f);
	Release(EInputAction::MoveRight);

	StepFor(0.3f);
	EXPECT_GT(GetVelocityX(), 0.f);

	StepFor(0.1f);
	EXPECT_FLOAT_EQ(GetVelocityX(), 0.f);
	EXPECT_EQ(player.GetAction(), valle::EPlayerAction::Idle);
}

TEST_F(PlayerTest, ReleasingRunAtFullSpeedSlowsDownToWalkSpeed)
{
	Settle();
	Hold(EInputAction::MoveRight);
	Hold(EInputAction::Run);
	StepFor(1.f);
	Release(EInputAction::Run);

	StepFor(0.1f);
	EXPECT_GT(GetVelocityX(), PhysicsConfig::MaxWalkSpeed);
	EXPECT_LT(GetVelocityX(), PhysicsConfig::MaxRunSpeed);

	StepFor(0.5f);
	EXPECT_FLOAT_EQ(GetVelocityX(), PhysicsConfig::MaxWalkSpeed);
}

TEST_F(PlayerTest, PressingAgainstTheMotionSkidsAndTurnsAround)
{
	Settle();
	Hold(EInputAction::MoveRight);
	StepFor(1.f);
	Release(EInputAction::MoveRight);
	Hold(EInputAction::MoveLeft);

	StepFor(0.05f);
	EXPECT_EQ(player.GetAction(), valle::EPlayerAction::Skidding);
	EXPECT_NEAR(GetVelocityX(), PhysicsConfig::MaxWalkSpeed - PhysicsConfig::SkidDeceleration * 0.05f, 0.01f);

	StepFor(0.15f);
	EXPECT_LT(GetVelocityX(), 0.f);
	EXPECT_EQ(player.AsEntity().GetFacing(), valle::EDirection::Left);
}

TEST_F(PlayerTest, PressingTheOtherWayInTheAirTurnsThePlayerAround)
{
	Settle();
	Hold(EInputAction::MoveRight);
	StepFor(0.5f);
	Hold(EInputAction::Jump);
	StepFor(0.1f);
	ASSERT_FALSE(player.IsGrounded());
	Release(EInputAction::MoveRight);
	Hold(EInputAction::MoveLeft);

	StepFor(0.02f);

	EXPECT_FALSE(player.IsGrounded());
	EXPECT_GT(GetVelocityX(), 0.f);
	EXPECT_EQ(player.AsEntity().GetFacing(), valle::EDirection::Left);
}

TEST_F(PlayerTest, HoldingJumpReachesAboutFourTiles)
{
	Settle();
	Hold(EInputAction::Jump);

	const float expectedHeight =
	    PhysicsConfig::StandingJumpSpeed * PhysicsConfig::StandingJumpSpeed / (2.f * PhysicsConfig::RisingGravity);
	EXPECT_NEAR(MeasureJumpHeight(), expectedHeight, 0.1f);
	EXPECT_EQ(context.jumpCount, 1);
}

TEST_F(PlayerTest, TappingJumpGivesALowJump)
{
	Settle();
	Hold(EInputAction::Jump);
	player.Update(Step, context);
	Release(EInputAction::Jump);

	const float expectedHeight =
	    PhysicsConfig::StandingJumpSpeed * PhysicsConfig::StandingJumpSpeed / (2.f * PhysicsConfig::FallingGravity);
	EXPECT_NEAR(MeasureJumpHeight(), expectedHeight, 0.15f);
}

TEST_F(PlayerTest, ARunningJumpIsHigher)
{
	Settle();
	Hold(EInputAction::MoveRight);
	Hold(EInputAction::Run);
	StepFor(1.f);
	Hold(EInputAction::Jump);

	const float expectedHeight =
	    PhysicsConfig::RunningJumpSpeed * PhysicsConfig::RunningJumpSpeed / (2.f * PhysicsConfig::RisingGravity);
	EXPECT_NEAR(MeasureJumpHeight(), expectedHeight, 0.12f);
}

TEST_F(PlayerTest, HoldingJumpDoesNotJumpAgainOnLanding)
{
	Settle();
	Hold(EInputAction::Jump);

	StepFor(2.f);

	EXPECT_EQ(context.jumpCount, 1);
	EXPECT_TRUE(player.IsGrounded());
}

TEST_F(PlayerTest, IsJumpingWhileRisingAndFallingAfterTheApex)
{
	Settle();
	Hold(EInputAction::Jump);

	StepFor(0.1f);
	EXPECT_EQ(player.GetAction(), valle::EPlayerAction::Jumping);
	EXPECT_FALSE(player.IsGrounded());

	StepFor(0.5f);
	EXPECT_EQ(player.GetAction(), valle::EPlayerAction::Falling);
}

TEST_F(PlayerTest, FallSpeedIsCappedAtTheTerminalSpeed)
{
	valle::Player fallingPlayer(1, {2, 0}, valle::EPlayerForm::Small);
	float fastestFall = 0.f;
	for (int step = 0; step < 120; ++step)
	{
		fallingPlayer.Update(Step, context);
		fastestFall = std::max(fastestFall, fallingPlayer.GetBody().velocityY);
	}

	EXPECT_FLOAT_EQ(fastestFall, PhysicsConfig::TerminalFallSpeed);
	EXPECT_TRUE(fallingPlayer.IsGrounded());
}

TEST_F(PlayerTest, CoyoteTimeAllowsAJumpJustAfterLeavingALedge)
{
	FakeGameContext ledgeContext(MakeTiles(Ledge()));
	valle::Player ledgePlayer(1, {2, 12}, valle::EPlayerForm::Small);
	WalkOffTheLedge(ledgePlayer, ledgeContext);
	ASSERT_FALSE(ledgePlayer.IsGrounded());

	for (int step = 0; step < 6; ++step)
	{
		ledgePlayer.Update(Step, ledgeContext);
	}
	ledgePlayer.SetActionHeld(EInputAction::Jump, true);
	ledgePlayer.Update(Step, ledgeContext);

	EXPECT_EQ(ledgeContext.jumpCount, 1);
	EXPECT_LT(ledgePlayer.GetBody().velocityY, 0.f);
}

TEST_F(PlayerTest, NoJumpLongAfterLeavingALedge)
{
	FakeGameContext ledgeContext(MakeTiles(Ledge()));
	valle::Player ledgePlayer(1, {2, 12}, valle::EPlayerForm::Small);
	WalkOffTheLedge(ledgePlayer, ledgeContext);

	for (int step = 0; step < 18; ++step)
	{
		ledgePlayer.Update(Step, ledgeContext);
	}
	ledgePlayer.SetActionHeld(EInputAction::Jump, true);
	for (int step = 0; step < 6; ++step)
	{
		ledgePlayer.Update(Step, ledgeContext);
	}

	EXPECT_EQ(ledgeContext.jumpCount, 0);
}

TEST_F(PlayerTest, AJumpPressedJustBeforeLandingTriggersOnLanding)
{
	valle::Player fallingPlayer(1, {2, 5}, valle::EPlayerForm::Small);
	while (fallingPlayer.GetBody().GetBottom() < 12.7f)
	{
		fallingPlayer.Update(Step, context);
	}
	fallingPlayer.SetActionHeld(EInputAction::Jump, true);

	for (int step = 0; step < 12; ++step)
	{
		fallingPlayer.Update(Step, context);
	}

	EXPECT_EQ(context.jumpCount, 1);
	EXPECT_LT(fallingPlayer.GetBody().velocityY, 0.f);
}

TEST_F(PlayerTest, AJumpPressedTooEarlyBeforeLandingIsIgnored)
{
	valle::Player fallingPlayer(1, {2, 5}, valle::EPlayerForm::Small);
	while (fallingPlayer.GetBody().GetBottom() < 10.f)
	{
		fallingPlayer.Update(Step, context);
	}
	fallingPlayer.SetActionHeld(EInputAction::Jump, true);

	for (int step = 0; step < 36; ++step)
	{
		fallingPlayer.Update(Step, context);
	}

	EXPECT_EQ(context.jumpCount, 0);
	EXPECT_TRUE(fallingPlayer.IsGrounded());
}

TEST_F(PlayerTest, HittingACeilingFromBelowReportsTheCell)
{
	FakeGameContext roomContext(MakeTiles({"..H", "", "", "..M...|", "######", "######"}));
	valle::Player roomPlayer(1, {2, 12}, valle::EPlayerForm::Small);
	for (int step = 0; step < 12; ++step)
	{
		roomPlayer.Update(Step, roomContext);
	}
	roomPlayer.SetActionHeld(EInputAction::Jump, true);

	for (int step = 0; step < 60; ++step)
	{
		roomPlayer.Update(Step, roomContext);
	}

	ASSERT_EQ(roomContext.bumpedCells.size(), 1u);
	EXPECT_EQ(roomContext.bumpedCells.front(), (valle::TileCell{2, 9}));
}

TEST_F(PlayerTest, FacesTheDirectionItWalks)
{
	Settle();
	Hold(EInputAction::MoveLeft);

	StepFor(0.1f);

	EXPECT_EQ(player.AsEntity().GetFacing(), valle::EDirection::Left);
	EXPECT_LT(GetVelocityX(), 0.f);
}

TEST_F(PlayerTest, ASmallPlayerCannotCrouch)
{
	Settle();
	Hold(EInputAction::Crouch);

	StepFor(0.1f);

	EXPECT_EQ(player.GetAction(), valle::EPlayerAction::Idle);
}

TEST_F(PlayerTest, ABigPlayerCrouchesAndStops)
{
	valle::Player bigPlayer(1, {2, 12}, valle::EPlayerForm::Big);
	for (int step = 0; step < 12; ++step)
	{
		bigPlayer.Update(Step, context);
	}
	bigPlayer.SetActionHeld(EInputAction::Crouch, true);
	bigPlayer.SetActionHeld(EInputAction::MoveRight, true);

	for (int step = 0; step < 12; ++step)
	{
		bigPlayer.Update(Step, context);
	}

	EXPECT_EQ(bigPlayer.GetAction(), valle::EPlayerAction::Crouching);
	EXPECT_FLOAT_EQ(bigPlayer.GetBody().velocityX, 0.f);
	EXPECT_FLOAT_EQ(bigPlayer.GetBody().GetBottom(), 13.f);
}
