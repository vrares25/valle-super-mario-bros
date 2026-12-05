#include "Block.h"

#include "Points.h"

namespace valle
{
	Block::Block(int id, EEntityType type, TileCell cell, std::optional<EEntityType> contents)
	    : Entity(id, type, MakeBodyInCell(cell, 1.f, 1.f)), m_cell(cell), m_contents(contents)
	{
	}

	TileCell Block::GetCell() const
	{
		return m_cell;
	}

	std::optional<EEntityType> Block::GetContents() const
	{
		return m_contents;
	}

	void Block::OnBumped(EPlayerForm bumperForm, IGameContext& context)
	{
		if (GetState() == EEntityState::Used)
		{
			return;
		}
		if (GetType() == EEntityType::BrickBlock)
		{
			if (bumperForm != EPlayerForm::Small)
			{
				context.ReportPointsAwarded(Points::BrokenBrick, GetX(), GetY());
				MarkForRemoval();
			}
			return;
		}

		if (m_contents == EEntityType::Coin)
		{
			context.ReportCoinCollected(GetX(), GetY() - 1.f);
		}
		else if (m_contents)
		{
			// A player who is already big gets the next power-up instead of a second mushroom.
			const bool isUpgraded = m_contents == EEntityType::Mushroom && bumperForm != EPlayerForm::Small;
			// The item starts inside the block and rises out of it (PowerUp).
			context.SpawnEntity(isUpgraded ? EEntityType::FireFlower : *m_contents, m_cell);
		}
		SetState(EEntityState::Used);
	}
} // namespace valle
