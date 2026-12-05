#pragma once

#include <SFML/Graphics.hpp>

#include <memory>
#include <vector>

#include "Scenes/IScene.h"

// Stack of scenes (implementation plan, section 4.3). Changes are queued and applied by ApplyPendingChanges
// after the current event or update, so a scene is never destroyed while one of its methods is running.
class SceneManager
{
public:
	void Push(std::unique_ptr<IScene> scene);
	void Pop();
	void ReplaceTop(std::unique_ptr<IScene> scene);
	// Removes every scene, then pushes this one (e.g. back to the main menu from the pause overlay).
	void ResetTo(std::unique_ptr<IScene> scene);
	void Clear();
	void ApplyPendingChanges();

	void HandleEvent(const sf::Event& event);
	void Update(float deltaSeconds);
	// Draws the top scene and, below overlays, the scenes they cover.
	void Draw(sf::RenderTarget& target);

	bool IsEmpty() const;

private:
	enum class EChangeKind
	{
		Push,
		Pop,
		Clear
	};

	struct PendingChange
	{
		EChangeKind kind;
		std::unique_ptr<IScene> scene;
	};

	std::vector<std::unique_ptr<IScene>> m_scenes;
	std::vector<PendingChange> m_pendingChanges;
};
