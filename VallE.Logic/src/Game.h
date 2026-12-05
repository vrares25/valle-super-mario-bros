#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "Entity.h"
#include "EntityFactory.h"
#include "IGameContext.h"
#include "Level.h"
#include "LevelParser.h"
#include "ObserverList.h"
#include "Player.h"
#include "VallE/IGame.h"

namespace valle
{
	// Reads the level at a path. The default reads the file with LevelParser; the tests pass levels in memory.
	using LevelLoader = std::function<Level(const std::string& path)>;

	// The game: a list of levels played in order, the fixed-step loop and the game rules.
	// Run-wide state (score, coins, lives, player form) lives here; per-level state (tiles, entities, player
	// position) is rebuilt from the level file whenever a level starts.
	class Game : public IGame, private IGameContext
	{
	public:
		static constexpr int StartingLives = 3;

		// Loads the first level immediately. Throws std::invalid_argument for an empty list and
		// LevelFormatError for a level that cannot be read.
		explicit Game(std::vector<std::string> levelPaths, LevelLoader levelLoader = &LevelParser::ParseFile);

		// Runs as many fixed steps as fit in the elapsed time (clamped to PhysicsConfig::MaxFrameDuration);
		// the remainder carries over to the next call. Nothing moves unless the status is Running.
		void Update(float deltaTime) override;
		void PressAction(EInputAction action) override;
		void ReleaseAction(EInputAction action) override;
		void Restart() override;
		void StartNextLevel() override;

		EGameStatus GetStatus() const override;
		int GetScore() const override;
		int GetCoins() const override;
		int GetLives() const override;
		int GetRemainingTime() const override;
		bool HasNextLevel() const override;
		std::size_t GetLevelIndex() const override;
		const IPlayer& GetPlayer() const override;
		// Blocks and other entities first, the player last (so it is drawn in front).
		std::vector<const IEntity*> GetEntities() const override;
		const ILevel& GetLevel() const override;

		void AddObserver(IGameObserver* observer) override;
		void RemoveObserver(IGameObserver* observer) override;

		// Rule hooks, not part of the public API; public so the tests can drive the rules directly.
		// Ends the level; the seconds left on the timer become points (Points::TimeBonusPerSecond).
		void CompleteLevel();
		// Takes a life (OnPlayerDied) and starts the death pause (PhysicsConfig::DeathPauseDuration); when it ends,
		// the game is over or the level starts again. Only while running, and once per life.
		void KillPlayer();
		// The same without the pause: ends the game when the last life is lost; otherwise the current level starts
		// again with a small player.
		void LoseLife();
		// IGameContext, public so the tests can check the fireball limit without a Fire-form run.
		void SpawnFireball(float x, float y, EDirection direction) override;
		// IGameContext, public so the tests can drive the stomp chain directly. Points::StompedEnemy, doubled for
		// every stomp since the player last stood on the ground.
		void ReportEnemyStomped(EEntityType enemyType, float x, float y) override;
		std::uint64_t GetStepCount() const;

	private:
		const TileMap& GetTileMap() const override;
		void ReportPlayerJumped() override;
		void ReportCeilingBump(TileCell cell) override;
		void ReportGoalReached() override;
		void ReportPointsAwarded(int points, float x, float y) override;
		void ReportCoinCollected(float x, float y) override;
		void ReportEnemyDefeated(EEntityType enemyType) override;
		void ReportPlayerFormChanged(EPlayerForm newForm) override;
		void ReportPlayerKilled() override;
		void SpawnEntity(EEntityType type, TileCell cell) override;

		void Step();
		// One life less, the power-up lost, observers told.
		void TakeLife();
		// After the death pause: game over, or the level again with the score and coins it started with.
		void FinishDeath();
		void UpdateActivation();
		// One step off the level timer; the player dies when it runs out.
		void UpdateTimer();
		// Player against every active entity (section 7.3); previousPlayerBottom decides stomps.
		void ResolvePlayerCollisions(float previousPlayerBottom);
		// Every pair of active entities other than the player and the blocks: enemies against each other
		// (turning around, sliding shells) and fireballs against enemies.
		void ResolveEntityPairs();
		// An enemy standing on a bumped block is knocked out.
		void KnockOutEnemiesOn(TileCell cell);
		// Removes the entities marked for removal or fallen out of the level, then adds the ones spawned
		// during the step.
		void FinishStep();
		bool HasFallenIntoPit(const PhysicsBody& body) const;
		void LoadLevel(std::size_t levelIndex);
		void SpawnEntities();
		// nullptr when the factory cannot build the type yet; uses up an id otherwise.
		std::unique_ptr<Entity> CreateEntity(const EntitySpawn& spawn);
		void SetStatus(EGameStatus newStatus);
		Entity* FindEntity(int id) const;

		ObserverList m_observerList;
		std::vector<std::string> m_levelPaths;
		LevelLoader m_levelLoader;
		EntityFactory m_entityFactory;

		std::size_t m_levelIndex = 0;
		std::unique_ptr<Level> m_level;
		std::unique_ptr<Player> m_player;
		std::vector<std::unique_ptr<Entity>> m_entities;
		// Spawned during the current step; they join m_entities when the step ends.
		std::vector<std::unique_ptr<Entity>> m_spawnedEntities;
		int m_nextEntityId = 1;
		float m_deathTimer = 0.f;
		// The level timer, in fixed steps so it counts down without rounding drift.
		std::int64_t m_timerSteps = 0;
		// Stomps since the player last stood on the ground.
		int m_stompChain = 0;
		// Score and coins when the current level started; a death that replays the level restores them.
		int m_levelStartScore = 0;
		int m_levelStartCoins = 0;

		float m_unsimulatedTime = 0.f;
		std::uint64_t m_stepCount = 0;

		EGameStatus m_status = EGameStatus::Running;
		int m_score = 0;
		int m_coins = 0;
		int m_lives = StartingLives;
		EPlayerForm m_playerForm = EPlayerForm::Small;
	};
} // namespace valle
