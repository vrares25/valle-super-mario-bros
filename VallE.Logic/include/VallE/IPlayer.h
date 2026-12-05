#pragma once

#include "VallE/EPlayerAction.h"
#include "VallE/EPlayerForm.h"
#include "VallE/IEntity.h"

namespace valle
{
	// Player-specific state, on top of the common entity view.
	//
	// IPlayer deliberately does NOT inherit IEntity. The internal Player class already implements IEntity
	// through its base class Entity; if IPlayer inherited IEntity as well, Player would contain two separate
	// IEntity subobjects (the "diamond" problem): the IEntity methods reached through IPlayer would stay pure
	// virtual and every conversion to IEntity would be ambiguous. Virtual inheritance would fix that, but it
	// would apply to every entity class and MSVC reports warning C4250 for this pattern at /W4.
	// The entity view of the player is reached through AsEntity() instead.
	class IPlayer
	{
	public:
		virtual ~IPlayer() = default;

		virtual const IEntity& AsEntity() const = 0;

		virtual EPlayerForm GetForm() const = 0;
		virtual EPlayerAction GetAction() const = 0;
		virtual bool IsGrounded() const = 0;
		virtual bool IsInvincible() const = 0;
	};
} // namespace valle
