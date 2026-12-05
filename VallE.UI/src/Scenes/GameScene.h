#pragma once

#include <SFML/Graphics.hpp>

#include <memory>
#include <optional>

#include "Audio/AudioObserver.h"
#include "Input/InputMapper.h"
#include "Rendering/Camera.h"
#include "Rendering/EffectsObserver.h"
#include "Rendering/EntityRenderer.h"
#include "Rendering/HudObserver.h"
#include "Scenes/IScene.h"
#include "Scenes/SceneContext.h"
#include "Sprites/PlayerAnimation.h"
#include "Tiles/TileAtlas.h"
#include "Tiles/TileMapRenderer.h"
#include "VallE/IGame.h"
#include "VallE/IGameObserver.h"
#include "Widgets/Label.h"

// The level being played. Owns the IGame, forwards the mapped input to it, follows the player with the camera
// and draws the tiles and the entities from the Logic queries. Observes the game for status changes: pausing
// pushes the pause overlay, the end of a level or of the run shows a message. The HUD draws over the world.
// The end of a level or of a run is recorded on the active profile and saved.
class GameScene : public IScene, private valle::IGameObserver
{
public:
	// Plays the catalog's levels from firstLevelIndex to the last one.
	GameScene(SceneContext& sceneContext, std::size_t firstLevelIndex);
	~GameScene() override;

	GameScene(const GameScene&) = delete;
	GameScene& operator=(const GameScene&) = delete;

	void HandleEvent(const sf::Event& event) override;
	void Update(float deltaSeconds) override;
	void Draw(sf::RenderTarget& target) override;
	void OnCovered() override;

private:
	void OnStatusChanged(valle::EGameStatus newStatus) override;
	void OnLevelStarted() override;

	void HandleEndOfLevelKey(const sf::Event& event);
	void ForwardInput(const InputChange& change);
	void ReleaseAllInput();
	void RebuildTilesIfNeeded();
	void DrawWorld(sf::RenderTarget& target);
	void DrawStatusMessage(sf::RenderTarget& target);
	void ReturnToMainMenu();
	void RecordProgress(bool isLevelCompleted);

	SceneContext& context;
	// Position in the catalog of the game's first level.
	std::size_t firstLevelIndex;
	std::unique_ptr<valle::IGame> game;
	Camera camera;
	EntityRenderer entityRenderer;
	PlayerAnimation playerAnimation;
	// Generated at the on-screen tile size; rebuilt when that size changes (resize, fullscreen).
	std::unique_ptr<TileAtlas> tileAtlas;
	std::optional<TileMapRenderer> tileMap;
	bool areTilesStale = true;
	Label statusLabel;
	// Declared after game: they unregister from the game when destroyed.
	HudObserver hud;
	AudioObserver audio;
	EffectsObserver effects;
	bool hasSaveFailed = false;
	// Seconds since the scene started; drives the invincibility blink.
	float elapsedSeconds = 0.f;
};
