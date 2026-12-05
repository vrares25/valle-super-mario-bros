// Entity rules on their own (implementation plan, section 13): stomp vs side hit, damage and invincibility,
// pickups and block contents. Each entity reports to a FakeGameContext instead of a whole Game.

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "Block.h"
#include "Coin.h"
#include "FakeGameContext.h"
#include "Fireball.h"
#include "Goomba.h"
#include "Koopa.h"
#include "Mushroom.h"
#include "PhysicsConfig.h"
#include "Player.h"
#include "Points.h"
#include "PowerUp.h"
#include "TestLevels.h"

namespace
{
	using valle::ECollisionSide;
	using valle::EEntityState;
	using valle::EEntityType;
	using valle::EPlayerForm;
	using valle::PhysicsConfig;

	constexpr float Step = PhysicsConfig::StepDuration;

	class EntityTest : public testing::Test
	{
	protected:
		// A hard block on column 0 of row 12, flat ground on rows 13 and 14.
		EntityTest()
		    : context(testlevels::MakeLevel({"H.M.......|", std::string(40, '#'), std::string(40, '#')}).GetTileMap())
		{
		}

		void StepFor(valle::Entity& entity, float seconds)
		{
			StepEntityFor(entity, seconds, context);
		}

		FakeGameContext context;
		valle::Player smallPlayer{1, {2, 12}, EPlayerForm::Small};
		valle::Player bigPlayer{2, {2, 12}, EPlayerForm::Big};
		valle::Goomba goomba{3, {3, 12}};
	};
} // namespace

TEST_F(EntityTest, AGoombaWalksLeftAndTurnsAroundAtAWall)
{
	EXPECT_EQ(goomba.GetFacing(), valle::EDirection::Left);

	// From column 3 to the hard block on column 0 takes about one second at the enemy walk speed.
	StepFor(goomba, 1.5f);

	EXPECT_EQ(goomba.GetFacing(), valle::EDirection::Right);
	EXPECT_FLOAT_EQ(goomba.GetBody().velocityX, PhysicsConfig::EnemyWalkSpeed);
	EXPECT_TRUE(goomba.GetBody().isGrounded);
}

TEST_F(EntityTest, AStompFlattensAGoombaAndRemovesItShortlyAfter)
{
	goomba.OnCollision(smallPlayer, ECollisionSide::Top, context);

	EXPECT_EQ(goomba.GetState(), EEntityState::Stomped);
	EXPECT_EQ(context.defeatedEnemies, std::vector<EEntityType>{EEntityType::Goomba});
	EXPECT_EQ(context.score, valle::Points::StompedEnemy);
	EXPECT_FALSE(goomba.IsMarkedForRemoval());

	StepFor(goomba, PhysicsConfig::StompedEnemyDuration + Step);

	EXPECT_TRUE(goomba.IsMarkedForRemoval());
}

TEST_F(EntityTest, ASideContactDoesNotDefeatAGoomba)
{
	goomba.OnCollision(smallPlayer, ECollisionSide::Left, context);

	EXPECT_EQ(goomba.GetState(), EEntityState::Normal);
	EXPECT_TRUE(context.defeatedEnemies.empty());
}

TEST_F(EntityTest, StompingBouncesThePlayerHigherWithJumpHeld)
{
	smallPlayer.OnCollision(goomba, ECollisionSide::Bottom, context);
	EXPECT_FLOAT_EQ(smallPlayer.GetBody().velocityY, -PhysicsConfig::StompBounceSpeed);

	bigPlayer.SetActionHeld(valle::EInputAction::Jump, true);
	bigPlayer.OnCollision(goomba, ECollisionSide::Bottom, context);
	EXPECT_FLOAT_EQ(bigPlayer.GetBody().velocityY, -PhysicsConfig::StompBounceSpeedJumpHeld);

	EXPECT_FALSE(context.isPlayerKilled);
	EXPECT_TRUE(context.formChanges.empty());
}

TEST_F(EntityTest, ASideHitKillsASmallPlayer)
{
	smallPlayer.OnCollision(goomba, ECollisionSide::Right, context);

	EXPECT_TRUE(context.isPlayerKilled);
}

TEST_F(EntityTest, ASideHitShrinksABigPlayerAndMakesItInvincible)
{
	const float bottom = bigPlayer.GetBody().GetBottom();

	bigPlayer.OnCollision(goomba, ECollisionSide::Right, context);

	EXPECT_EQ(bigPlayer.GetForm(), EPlayerForm::Small);
	EXPECT_FLOAT_EQ(bigPlayer.AsEntity().GetHeight(), PhysicsConfig::SmallPlayerHeight);
	EXPECT_FLOAT_EQ(bigPlayer.GetBody().GetBottom(), bottom);
	EXPECT_TRUE(bigPlayer.IsInvincible());
	EXPECT_EQ(context.formChanges, std::vector<EPlayerForm>{EPlayerForm::Small});

	// A second hit during the invincibility window is ignored.
	bigPlayer.OnCollision(goomba, ECollisionSide::Left, context);
	EXPECT_FALSE(context.isPlayerKilled);
}

TEST_F(EntityTest, InvincibilityWearsOffAfterItsDuration)
{
	bigPlayer.TakeDamage(context);

	StepFor(bigPlayer, PhysicsConfig::InvincibilityDuration - 0.1f);
	EXPECT_TRUE(bigPlayer.IsInvincible());

	StepFor(bigPlayer, 0.2f);
	EXPECT_FALSE(bigPlayer.IsInvincible());

	bigPlayer.TakeDamage(context);
	EXPECT_TRUE(context.isPlayerKilled);
}

TEST_F(EntityTest, AStompedGoombaNoLongerHurts)
{
	goomba.OnCollision(smallPlayer, ECollisionSide::Top, context);

	smallPlayer.OnCollision(goomba, ECollisionSide::Right, context);

	EXPECT_FALSE(context.isPlayerKilled);
}

TEST_F(EntityTest, AMushroomMakesASmallPlayerBigAndIsCollected)
{
	valle::Mushroom mushroom(4, {3, 12});
	const float bottom = smallPlayer.GetBody().GetBottom();

	smallPlayer.OnCollision(mushroom, ECollisionSide::Right, context);
	mushroom.OnCollision(smallPlayer, ECollisionSide::Left, context);

	EXPECT_EQ(smallPlayer.GetForm(), EPlayerForm::Big);
	EXPECT_FLOAT_EQ(smallPlayer.AsEntity().GetHeight(), PhysicsConfig::BigPlayerHeight);
	EXPECT_FLOAT_EQ(smallPlayer.GetBody().GetBottom(), bottom);
	EXPECT_EQ(context.formChanges, std::vector<EPlayerForm>{EPlayerForm::Big});
	EXPECT_EQ(context.score, valle::Points::PowerUp);
	EXPECT_TRUE(mushroom.IsMarkedForRemoval());
}

TEST_F(EntityTest, AMushroomWalksRight)
{
	valle::Mushroom mushroom(4, {3, 12});
	const float startX = mushroom.GetX();

	StepFor(mushroom, 0.5f);

	EXPECT_GT(mushroom.GetX(), startX + 1.f);
	EXPECT_EQ(mushroom.GetFacing(), valle::EDirection::Right);
}

TEST_F(EntityTest, TouchingACoinCollectsIt)
{
	valle::Coin coin(4, {3, 12});

	coin.OnCollision(smallPlayer, ECollisionSide::Left, context);

	EXPECT_EQ(context.coins, 1);
	EXPECT_TRUE(coin.IsMarkedForRemoval());
}

TEST_F(EntityTest, AQuestionBlockGivesItsCoinOnceThenIsUsed)
{
	valle::Block block(4, EEntityType::QuestionBlock, {3, 9}, EEntityType::Coin);

	block.OnBumped(EPlayerForm::Small, context);
	block.OnBumped(EPlayerForm::Small, context);

	EXPECT_EQ(context.coins, 1);
	EXPECT_EQ(block.GetState(), EEntityState::Used);
	EXPECT_FALSE(block.IsMarkedForRemoval());
}

TEST_F(EntityTest, AQuestionBlockReleasesAMushroomInsideItselfForASmallPlayer)
{
	valle::Block block(4, EEntityType::QuestionBlock, {3, 9}, EEntityType::Mushroom);

	block.OnBumped(EPlayerForm::Small, context);

	// The item rises out of the block on its own (PowerUp).
	ASSERT_EQ(context.spawns.size(), 1u);
	EXPECT_EQ(context.spawns[0].first, EEntityType::Mushroom);
	EXPECT_EQ(context.spawns[0].second, (valle::TileCell{3, 9}));
	EXPECT_EQ(context.coins, 0);
}

TEST_F(EntityTest, AMushroomBlockReleasesAFireFlowerForABigPlayer)
{
	valle::Block block(4, EEntityType::QuestionBlock, {3, 9}, EEntityType::Mushroom);

	block.OnBumped(EPlayerForm::Big, context);

	ASSERT_EQ(context.spawns.size(), 1u);
	EXPECT_EQ(context.spawns[0].first, EEntityType::FireFlower);
}

TEST_F(EntityTest, ASmallPlayerOnlyBumpsABrick)
{
	valle::Block brick(4, EEntityType::BrickBlock, {3, 9}, std::nullopt);

	brick.OnBumped(EPlayerForm::Small, context);

	EXPECT_FALSE(brick.IsMarkedForRemoval());
	EXPECT_EQ(brick.GetState(), EEntityState::Normal);
	EXPECT_EQ(context.score, 0);
}

TEST_F(EntityTest, ABigPlayerBreaksABrick)
{
	valle::Block brick(4, EEntityType::BrickBlock, {3, 9}, std::nullopt);

	brick.OnBumped(EPlayerForm::Big, context);

	EXPECT_TRUE(brick.IsMarkedForRemoval());
	EXPECT_EQ(context.score, valle::Points::BrokenBrick);
}

namespace
{
	// Flat ground over the whole width; the required flagpole stands on column 0, behind the start.
	FakeGameContext MakeOpenGround()
	{
		const std::string ground(40, '#');
		return FakeGameContext(testlevels::MakeLevel({"|", "M", ground, ground}).GetTileMap());
	}
} // namespace
TEST_F(EntityTest, AStompPutsAKoopaInItsShell)
{
	valle::Koopa koopa(4, {3, 12});
	const float bottom = koopa.GetBody().GetBottom();

	koopa.OnCollision(smallPlayer, ECollisionSide::Top, context);

	EXPECT_EQ(koopa.GetState(), EEntityState::InShell);
	EXPECT_FLOAT_EQ(koopa.GetHeight(), PhysicsConfig::EnemySize);
	EXPECT_FLOAT_EQ(koopa.GetBody().GetBottom(), bottom);
	EXPECT_FLOAT_EQ(koopa.GetBody().velocityX, 0.f);
	EXPECT_EQ(context.defeatedEnemies, std::vector<EEntityType>{EEntityType::Koopa});
	EXPECT_EQ(context.score, valle::Points::StompedEnemy);
}

TEST_F(EntityTest, TouchingAStillShellKicksItAwayFromThePlayer)
{
	valle::Koopa koopa(4, {3, 12});
	koopa.OnCollision(smallPlayer, ECollisionSide::Top, context);
	StepFor(koopa, PhysicsConfig::KickGraceDuration + Step);

	// The player stands on column 2, left of the shell.
	koopa.OnCollision(smallPlayer, ECollisionSide::Left, context);

	EXPECT_EQ(koopa.GetState(), EEntityState::ShellSliding);
	EXPECT_FLOAT_EQ(koopa.GetBody().velocityX, PhysicsConfig::ShellSlideSpeed);
	EXPECT_EQ(context.score, valle::Points::StompedEnemy + valle::Points::KickedShell);
}

TEST_F(EntityTest, AFreshlyKickedShellDoesNotHurtTheKickerButLaterItDoes)
{
	valle::Koopa koopa(4, {3, 12});
	koopa.OnCollision(smallPlayer, ECollisionSide::Top, context);
	StepFor(koopa, PhysicsConfig::KickGraceDuration + Step);
	koopa.OnCollision(smallPlayer, ECollisionSide::Left, context);

	smallPlayer.OnCollision(koopa, ECollisionSide::Right, context);
	EXPECT_FALSE(context.isPlayerKilled);

	StepFor(koopa, PhysicsConfig::KickGraceDuration + Step);
	smallPlayer.OnCollision(koopa, ECollisionSide::Right, context);
	EXPECT_TRUE(context.isPlayerKilled);
}

TEST_F(EntityTest, StompingASlidingShellStopsIt)
{
	valle::Koopa koopa(4, {3, 12});
	koopa.OnCollision(smallPlayer, ECollisionSide::Top, context);
	StepFor(koopa, PhysicsConfig::KickGraceDuration + Step);
	koopa.OnCollision(smallPlayer, ECollisionSide::Left, context);
	StepFor(koopa, PhysicsConfig::KickGraceDuration + Step);

	smallPlayer.OnCollision(koopa, ECollisionSide::Bottom, context);
	koopa.OnCollision(smallPlayer, ECollisionSide::Top, context);

	EXPECT_EQ(koopa.GetState(), EEntityState::InShell);
	EXPECT_FLOAT_EQ(koopa.GetBody().velocityX, 0.f);
	EXPECT_LT(smallPlayer.GetBody().velocityY, 0.f);
	EXPECT_FALSE(context.isPlayerKilled);
}

TEST_F(EntityTest, AShellLeftAloneGetsBackUp)
{
	valle::Koopa koopa(4, {3, 12});
	koopa.OnCollision(smallPlayer, ECollisionSide::Top, context);

	StepFor(koopa, PhysicsConfig::ShellWakeUpDuration + Step);

	EXPECT_EQ(koopa.GetState(), EEntityState::Normal);
	EXPECT_FLOAT_EQ(koopa.GetHeight(), PhysicsConfig::KoopaHeight);
	EXPECT_FLOAT_EQ(koopa.GetBody().velocityX, -PhysicsConfig::EnemyWalkSpeed);
}

TEST_F(EntityTest, ASlidingShellKnocksOutAGoombaThatFallsOutOfTheLevel)
{
	valle::Koopa koopa(4, {5, 12});
	koopa.OnCollision(smallPlayer, ECollisionSide::Top, context);
	StepFor(koopa, PhysicsConfig::KickGraceDuration + Step);
	koopa.OnCollision(smallPlayer, ECollisionSide::Right, context);
	const int scoreBefore = context.score;

	koopa.OnCollision(goomba, ECollisionSide::Left, context);
	goomba.OnCollision(koopa, ECollisionSide::Right, context);

	EXPECT_EQ(goomba.GetState(), EEntityState::KnockedOut);
	EXPECT_EQ(context.score, scoreBefore + valle::Points::KnockedOutEnemy);
	EXPECT_EQ(koopa.GetState(), EEntityState::ShellSliding);
	// A knocked-out enemy no longer touches the player.
	smallPlayer.OnCollision(goomba, ECollisionSide::Right, context);
	EXPECT_FALSE(context.isPlayerKilled);
	// It falls through the ground (rows 13 and 14).
	StepFor(goomba, 1.f);
	EXPECT_GT(goomba.GetY(), 15.f);
}

TEST_F(EntityTest, TwoWalkingEnemiesTurnAwayFromEachOther)
{
	valle::Goomba leftGoomba(4, {2, 12});

	// The Goomba on column 3 walks left into the one on column 2.
	goomba.OnCollision(leftGoomba, ECollisionSide::Left, context);
	leftGoomba.OnCollision(goomba, ECollisionSide::Right, context);

	EXPECT_FLOAT_EQ(goomba.GetBody().velocityX, PhysicsConfig::EnemyWalkSpeed);
	EXPECT_EQ(goomba.GetFacing(), valle::EDirection::Right);
	EXPECT_FLOAT_EQ(leftGoomba.GetBody().velocityX, -PhysicsConfig::EnemyWalkSpeed);
	EXPECT_EQ(leftGoomba.GetFacing(), valle::EDirection::Left);
}

// --- Fire Flower and fireballs -------------------------------------------------------------------------------

TEST_F(EntityTest, AFireFlowerMakesASmallPlayerBigAndABigPlayerFire)
{
	valle::PowerUp flower(4, EEntityType::FireFlower, {3, 12});

	smallPlayer.OnCollision(flower, ECollisionSide::Right, context);
	bigPlayer.OnCollision(flower, ECollisionSide::Right, context);
	flower.OnCollision(bigPlayer, ECollisionSide::Left, context);

	EXPECT_EQ(smallPlayer.GetForm(), EPlayerForm::Big);
	EXPECT_EQ(bigPlayer.GetForm(), EPlayerForm::Fire);
	EXPECT_FLOAT_EQ(bigPlayer.AsEntity().GetHeight(), PhysicsConfig::BigPlayerHeight);
	EXPECT_EQ(context.score, valle::Points::PowerUp);
	EXPECT_TRUE(flower.IsMarkedForRemoval());
}

TEST_F(EntityTest, AFirePlayerThrowsOneFireballPerPressTowardsItsFacing)
{
	valle::Player firePlayer(4, {2, 12}, EPlayerForm::Fire);
	StepFor(firePlayer, 0.1f);

	firePlayer.SetActionHeld(valle::EInputAction::Fire, true);
	StepFor(firePlayer, 0.5f);

	ASSERT_EQ(context.fireballs.size(), 1u);
	EXPECT_EQ(context.fireballs[0].direction, valle::EDirection::Right);
	EXPECT_FLOAT_EQ(context.fireballs[0].x, firePlayer.GetBody().GetRight());

	firePlayer.SetActionHeld(valle::EInputAction::Fire, false);
	firePlayer.SetActionHeld(valle::EInputAction::Fire, true);
	StepFor(firePlayer, Step);
	EXPECT_EQ(context.fireballs.size(), 2u);
}

TEST_F(EntityTest, OnlyTheFireFormThrowsFireballs)
{
	bigPlayer.SetActionHeld(valle::EInputAction::Fire, true);

	StepFor(bigPlayer, 0.1f);

	EXPECT_TRUE(context.fireballs.empty());
}

TEST_F(EntityTest, AFireballKnocksOutAnEnemyAndBursts)
{
	valle::Fireball fireball(4, 2.f, 12.f, valle::EDirection::Right);

	fireball.OnCollision(goomba, ECollisionSide::Right, context);
	goomba.OnCollision(fireball, ECollisionSide::Left, context);

	EXPECT_EQ(goomba.GetState(), EEntityState::KnockedOut);
	EXPECT_EQ(context.defeatedEnemies, std::vector<EEntityType>{EEntityType::Goomba});
	EXPECT_TRUE(fireball.IsMarkedForRemoval());
}

TEST(EntityOpenGroundTest, AFireballBouncesAlongTheGround)
{
	FakeGameContext openGround = MakeOpenGround();
	valle::Fireball fireball(4, 4.f, 12.f, valle::EDirection::Right);
	bool hasLanded = false;
	float highestTopAfterLanding = 15.f;

	for (int step = 0; step < 60; ++step)
	{
		fireball.Update(Step, openGround);
		EXPECT_LE(fireball.GetBody().GetBottom(), 13.f);
		if (fireball.GetBody().isGrounded)
		{
			hasLanded = true;
		}
		else if (hasLanded)
		{
			highestTopAfterLanding = std::min(highestTopAfterLanding, fireball.GetY());
		}
	}

	EXPECT_FALSE(fireball.IsMarkedForRemoval());
	EXPECT_TRUE(hasLanded);
	EXPECT_LT(highestTopAfterLanding, 13.f - PhysicsConfig::FireballSize - 0.2f);
	EXPECT_GT(fireball.GetX(), 8.f);
}

TEST_F(EntityTest, AFireballBurstsAgainstAWall)
{
	// The hard block on column 0 of row 12.
	valle::Fireball fireball(4, 2.f, 12.5f, valle::EDirection::Left);

	StepFor(fireball, 0.3f);

	EXPECT_TRUE(fireball.IsMarkedForRemoval());
}

TEST(EntityOpenGroundTest, AFireballThatHitsNothingDisappearsAfterItsLifetime)
{
	FakeGameContext openGround = MakeOpenGround();
	valle::Fireball fireball(4, 4.f, 12.f, valle::EDirection::Right);

	StepEntityFor(fireball, PhysicsConfig::FireballLifetime - 0.1f, openGround);
	EXPECT_FALSE(fireball.IsMarkedForRemoval());

	StepEntityFor(fireball, 0.2f, openGround);
	EXPECT_TRUE(fireball.IsMarkedForRemoval());
}

// --- Items rising out of blocks, player hitbox -------------------------------------------------------------

TEST_F(EntityTest, APowerUpRisesOutOfItsBlockBeforeItMoves)
{
	// Released inside the hard block on column 0 of row 12.
	valle::Mushroom mushroom(4, {0, 12});
	const float startX = mushroom.GetX();
	const float startY = mushroom.GetY();

	StepFor(mushroom, 0.25f);
	EXPECT_FLOAT_EQ(mushroom.GetX(), startX);
	EXPECT_LT(mushroom.GetY(), startY);

	StepFor(mushroom, 0.5f);
	EXPECT_NEAR(mushroom.GetBody().GetBottom(), 12.f, 0.02f);
	EXPECT_GT(mushroom.GetX(), startX);
}

TEST_F(EntityTest, ABigPlayerCrouchesWithASmallHitbox)
{
	StepFor(bigPlayer, 0.1f);
	bigPlayer.SetActionHeld(valle::EInputAction::Crouch, true);
	StepFor(bigPlayer, Step * 2.f);

	EXPECT_FLOAT_EQ(bigPlayer.AsEntity().GetHeight(), PhysicsConfig::SmallPlayerHeight);
	EXPECT_FLOAT_EQ(bigPlayer.GetBody().GetBottom(), 13.f);

	bigPlayer.SetActionHeld(valle::EInputAction::Crouch, false);
	StepFor(bigPlayer, Step);
	EXPECT_FLOAT_EQ(bigPlayer.AsEntity().GetHeight(), PhysicsConfig::BigPlayerHeight);
}

TEST(EntityLowCeilingTest, APlayerThatGrowsUnderALowCeilingWaitsForRoomAbove)
{
	// A hard block right above the player's head; open sky from column 3 on.
	const std::string ground(40, '#');
	FakeGameContext lowCeiling(testlevels::MakeLevel({"..H", "..M.......|", ground, ground}).GetTileMap());
	valle::Player player(1, {2, 12}, EPlayerForm::Small);
	valle::Mushroom mushroom(2, {3, 12});

	player.OnCollision(mushroom, ECollisionSide::Right, lowCeiling);

	EXPECT_EQ(player.GetForm(), EPlayerForm::Big);
	EXPECT_FLOAT_EQ(player.AsEntity().GetHeight(), PhysicsConfig::SmallPlayerHeight);

	player.SetActionHeld(valle::EInputAction::MoveRight, true);
	for (int step = 0; step < 60; ++step)
	{
		player.Update(Step, lowCeiling);
	}

	EXPECT_FLOAT_EQ(player.AsEntity().GetHeight(), PhysicsConfig::BigPlayerHeight);
	EXPECT_FLOAT_EQ(player.GetBody().GetBottom(), 13.f);
}
