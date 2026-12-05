#pragma once

#include <SFML/Graphics.hpp>

#include <filesystem>
#include <map>
#include <memory>
#include <string>

// Finds, loads and caches the files in assets/ (implementation plan, section 9.1).
// Paths are resolved relative to the executable, so the game runs both from Visual Studio and from the output
// folder; no other class may hardcode an asset path.
class AssetManager
{
public:
	// Every level file in it is played, in file name order (ILevelCatalog).
	static constexpr const char* LevelsDirectory = "levels";

	// Uses assets/ next to the executable, or assets/ in the working directory when there is none.
	AssetManager();
	explicit AssetManager(std::filesystem::path assetsRoot);

	std::filesystem::path Resolve(const std::string& relativePath) const;

	// Loaded once; the reference stays valid as long as the asset manager. Throws when the file is missing.
	const sf::Font& GetFont(const std::string& relativePath);
	const sf::Font& GetMenuFont();

private:
	const sf::Font& LoadFontOnce(const std::string& cacheKey, const std::filesystem::path& file);

	std::filesystem::path m_root;
	std::map<std::string, std::unique_ptr<sf::Font>> m_fonts;
};
