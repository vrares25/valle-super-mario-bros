#pragma once

#include "Entity.h"

namespace valle
{
	// Base of the enemies (Goomba, Koopa): what they share when they meet the player, each other, a fireball or
	// a block bumped under them.
	// - Two walking enemies that touch turn away from each other.
	// - Knocked out (by a sliding shell, a fireball or a bumped block), an enemy hops up and falls out of the
	//   level through the tiles; it no longer touches anything.
	// The Player decides on its side whether a contact is a stomp or hurts, from CanBeStomped and IsHarmful.
	class Enemy : public Entity
	{
	public:
		using Entity::Entity;

		void OnCollision(Entity& other, ECollisionSide side, IGameContext& context) override;

		// Awards the points and reports the defeat. Does nothing to an enemy that is already defeated.
		void KnockOut(IGameContext& context);
		// Stomped or knocked out: scenery that no longer interacts.
		bool IsDefeated() const;
		virtual bool CanBeStomped() const;
		virtual bool IsHarmful() const;

	protected:
		// The falling motion of a knocked-out enemy; returns false (and does nothing) otherwise, so the subclass
		// runs its own update.
		bool UpdateKnockedOut(float duration);
		virtual void OnPlayerContact(Entity& player, ECollisionSide side, IGameContext& context) = 0;
		// Contact with another enemy that is not defeated. By default a walking enemy turns away from it.
		virtual void OnEnemyContact(Enemy& other, IGameContext& context);
		void TurnAwayFrom(const Entity& other);
		// Enemies walk towards the player's start: at the walking speed, facing left.
		void StartWalkingLeft();
	};
} // namespace valle
