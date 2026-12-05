#pragma once

#include <cmath>
#include <utility>
#include <vector>

#include "Entity.h"
#include "IGameContext.h"
#include "PhysicsConfig.h"
#include "Points.h"
#include "TileMap.h"

// Updates the entity at the real fixed step for the given time.
inline void StepEntityFor(valle::Entity& entity, float seconds, valle::IGameContext& context)
{
	const long steps = std::lround(seconds / valle::PhysicsConfig::StepDuration);
	for (long step = 0; step < steps; ++step)
	{
		entity.Update(valle::PhysicsConfig::StepDuration, context);
	}
}

// Records what an entity reports, so entity behaviour can be tested without a whole Game.
class FakeGameContext : public valle::IGameContext
{
public:
	explicit FakeGameContext(valle::TileMap map) : tileMap(std::move(map)) {}

	const valle::TileMap& GetTileMap() const override
	{
		return tileMap;
	}

	void ReportPlayerJumped() override
	{
		++jumpCount;
	}

	void ReportCeilingBump(valle::TileCell cell) override
	{
		bumpedCells.push_back(cell);
	}

	void ReportGoalReached() override
	{
		isGoalReached = true;
	}

	void ReportPointsAwarded(int points, float /*x*/, float /*y*/) override
	{
		score += points;
	}

	void ReportCoinCollected(float /*x*/, float /*y*/) override
	{
		++coins;
	}

	void ReportEnemyDefeated(valle::EEntityType enemyType) override
	{
		defeatedEnemies.push_back(enemyType);
	}

	// No chain here: every stomp is worth the base points (the chain is Game's rule).
	void ReportEnemyStomped(valle::EEntityType enemyType, float x, float y) override
	{
		ReportEnemyDefeated(enemyType);
		ReportPointsAwarded(valle::Points::StompedEnemy, x, y);
	}

	void ReportPlayerFormChanged(valle::EPlayerForm newForm) override
	{
		formChanges.push_back(newForm);
	}

	void ReportPlayerKilled() override
	{
		isPlayerKilled = true;
	}

	void SpawnEntity(valle::EEntityType type, valle::TileCell cell) override
	{
		spawns.push_back({type, cell});
	}

	void SpawnFireball(float x, float y, valle::EDirection direction) override
	{
		fireballs.push_back({x, y, direction});
	}

	struct FireballSpawn
	{
		float x;
		float y;
		valle::EDirection direction;
	};

	valle::TileMap tileMap;
	int jumpCount = 0;
	std::vector<valle::TileCell> bumpedCells;
	bool isGoalReached = false;
	int score = 0;
	int coins = 0;
	std::vector<valle::EEntityType> defeatedEnemies;
	std::vector<valle::EPlayerForm> formChanges;
	bool isPlayerKilled = false;
	std::vector<std::pair<valle::EEntityType, valle::TileCell>> spawns;
	std::vector<FireballSpawn> fireballs;
};
