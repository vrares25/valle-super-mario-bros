#pragma once

#include "VallE/ETileType.h"

namespace valle
{
	// Read-only view of the level grid, used by the UI to draw the tiles.
	// The grid is measured in tiles: column 0 is the left edge, row 0 is the top edge.
	// There is no tile size: one tile is always one world unit.
	class ILevel
	{
	public:
		virtual ~ILevel() = default;

		virtual int GetWidth() const = 0;
		virtual int GetHeight() const = 0;
		// Returns ETileType::Empty for any cell outside the level, so callers do not need to check bounds.
		virtual ETileType GetTile(int column, int row) const = 0;
	};
} // namespace valle
