#pragma once

#include <compare>
#include <optional>
#include <vector>

#include "VallE/ETileType.h"

namespace valle
{
	// One cell of the level grid: column 0 is the left edge, row 0 is the top edge.
	struct TileCell
	{
		int column = 0;
		int row = 0;

		auto operator<=>(const TileCell&) const = default;
	};

	// The collision grid of a level. Two layers share the same cells:
	// - tiles (ground, pipes, ...), which never change during a level;
	// - blocks (brick and question blocks), which are entities but collide exactly like a tile.
	//   A block can disappear (a broken brick), so it is a separate layer that refers to the entity id.
	class TileMap
	{
	public:
		TileMap(int width, int height);

		int GetWidth() const;
		int GetHeight() const;

		// ETileType::Empty for any cell outside the map, so callers do not need to check bounds.
		ETileType GetTile(TileCell cell) const;
		// Cells outside the map are ignored.
		void SetTile(TileCell cell, ETileType tileType);

		std::optional<int> GetBlockAt(TileCell cell) const;
		void SetBlock(TileCell cell, int entityId);
		void ClearBlock(TileCell cell);

		// True for every non-empty tile and for every block. Cells outside the map are never solid:
		// the level edges are handled by the collision system and the bottom is a pit.
		bool IsSolid(TileCell cell) const;

	private:
		static constexpr int NoBlock = -1;

		bool Contains(TileCell cell) const;
		std::size_t GetIndex(TileCell cell) const;

		int m_width;
		int m_height;
		std::vector<ETileType> m_tiles;
		std::vector<int> m_blockIds;
	};
} // namespace valle
