#pragma once

#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>

namespace valle
{
	// The playable levels, in play order (UC-03): every level file of a folder, sorted by file name, so
	// 1-1.txt comes before 1-2.txt. Files that are not valid levels are left out.
	class ILevelCatalog
	{
	public:
		virtual ~ILevelCatalog() = default;

		// Factory method: reads the folder once. A missing folder gives an empty catalog.
		static std::unique_ptr<ILevelCatalog> Produce(const std::filesystem::path& levelsDirectory);

		virtual std::size_t GetLevelCount() const = 0;
		// The name= line of the level file.
		virtual const std::string& GetLevelName(std::size_t index) const = 0;
		virtual const std::string& GetLevelPath(std::size_t index) const = 0;
	};
} // namespace valle
