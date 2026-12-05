#include "LevelParser.h"

#include <charconv>
#include <fstream>
#include <optional>
#include <sstream>
#include <vector>

#include "LevelLegend.h"
#include "TextLine.h"

namespace valle
{
	namespace
	{
		const std::string HeaderSeparator = "---";

		struct NumberedLine
		{
			int number;
			std::string text;
		};

		std::vector<NumberedLine> SplitLines(const std::string& text)
		{
			std::vector<NumberedLine> lines;
			std::istringstream stream(text);
			std::string line;
			int number = 0;
			while (ReadTextLine(stream, line))
			{
				++number;
				lines.push_back({number, line});
			}
			return lines;
		}

		[[noreturn]] void Fail(int lineNumber, const std::string& message)
		{
			throw LevelFormatError("line " + std::to_string(lineNumber) + ": " + message);
		}

		int ParseTimeLimit(const NumberedLine& line, const std::string& value)
		{
			int seconds = 0;
			const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), seconds);
			if (error != std::errc() || end != value.data() + value.size() || seconds <= 0)
			{
				Fail(line.number, "time must be a positive whole number of seconds, got '" + value + "'");
			}
			return seconds;
		}

		void ReadHeaderLine(const NumberedLine& line, LevelInfo& info)
		{
			const std::size_t equalsSign = line.text.find('=');
			if (equalsSign == std::string::npos)
			{
				Fail(line.number, "expected key=value or '" + HeaderSeparator + "', got '" + line.text + "'");
			}
			const std::string key = line.text.substr(0, equalsSign);
			const std::string value = line.text.substr(equalsSign + 1);
			if (key == "name")
			{
				info.name = value;
			}
			else if (key == "time")
			{
				info.timeLimit = ParseTimeLimit(line, value);
			}
			else if (key == "background")
			{
				info.background = value;
			}
			else
			{
				Fail(line.number, "unknown key '" + key + "'");
			}
		}

		struct GridContent
		{
			std::optional<TileCell> playerSpawn;
			std::vector<EntitySpawn> entitySpawns;
			bool hasGoal = false;
		};

		void ReadGridCell(const NumberedLine& line, TileCell cell, TileMap& tileMap, GridContent& content)
		{
			const char symbol = line.text[static_cast<std::size_t>(cell.column)];
			if (symbol == LevelLegend::PlayerSpawnSymbol)
			{
				if (content.playerSpawn)
				{
					Fail(line.number, "a second player start 'M' at column " + std::to_string(cell.column + 1));
				}
				content.playerSpawn = cell;
			}
			else if (const std::optional<ETileType> tileType = LevelLegend::FindTile(symbol))
			{
				tileMap.SetTile(cell, *tileType);
				content.hasGoal = content.hasGoal || *tileType == ETileType::FlagPole;
			}
			else if (const std::optional<EntitySymbol> entity = LevelLegend::FindEntity(symbol))
			{
				content.entitySpawns.push_back({entity->type, cell, entity->contents});
			}
			else
			{
				Fail(line.number,
				     std::string("unknown symbol '") + symbol + "' at column " + std::to_string(cell.column + 1));
			}
		}
	} // namespace

	Level LevelParser::Parse(const std::string& text)
	{
		const std::vector<NumberedLine> lines = SplitLines(text);

		LevelInfo info;
		std::size_t lineIndex = 0;
		for (; lineIndex < lines.size() && lines[lineIndex].text != HeaderSeparator; ++lineIndex)
		{
			if (!lines[lineIndex].text.empty())
			{
				ReadHeaderLine(lines[lineIndex], info);
			}
		}
		if (lineIndex == lines.size())
		{
			throw LevelFormatError("missing the '" + HeaderSeparator + "' line between the header and the grid");
		}
		const int separatorLine = lines[lineIndex].number;
		if (info.name.empty())
		{
			Fail(separatorLine, "the header has no name=...");
		}

		// Grid rows follow the separator; trailing empty lines are ignored.
		std::vector<NumberedLine> rows(lines.begin() + static_cast<std::ptrdiff_t>(lineIndex) + 1, lines.end());
		while (!rows.empty() && rows.back().text.empty())
		{
			rows.pop_back();
		}
		if (static_cast<int>(rows.size()) != LevelHeight)
		{
			Fail(separatorLine,
			     "the grid must have " + std::to_string(LevelHeight) + " rows, found " + std::to_string(rows.size()));
		}

		const int width = static_cast<int>(rows.front().text.size());
		if (width < MinimumLevelWidth)
		{
			Fail(rows.front().number, "the grid must be at least " + std::to_string(MinimumLevelWidth) +
			                              " columns wide, found " + std::to_string(width));
		}

		TileMap tileMap(width, LevelHeight);
		GridContent content;
		for (int row = 0; row < LevelHeight; ++row)
		{
			const NumberedLine& line = rows[static_cast<std::size_t>(row)];
			if (static_cast<int>(line.text.size()) != width)
			{
				Fail(line.number, "every row must be " + std::to_string(width) + " columns wide, found " +
				                      std::to_string(line.text.size()));
			}
			for (int column = 0; column < width; ++column)
			{
				ReadGridCell(line, {column, row}, tileMap, content);
			}
		}

		if (!content.playerSpawn)
		{
			Fail(separatorLine, "the grid has no player start 'M'");
		}
		if (!content.hasGoal)
		{
			Fail(separatorLine, "the grid has no flagpole '|' to finish the level");
		}
		return Level(std::move(info), std::move(tileMap), *content.playerSpawn, std::move(content.entitySpawns));
	}

	Level LevelParser::ParseFile(const std::string& path)
	{
		std::ifstream file(path, std::ios::binary);
		if (!file)
		{
			throw LevelFormatError(path + ": the file cannot be opened");
		}
		std::ostringstream text;
		text << file.rdbuf();
		try
		{
			return Parse(text.str());
		}
		catch (const LevelFormatError& error)
		{
			throw LevelFormatError(path + ": " + error.what());
		}
	}
} // namespace valle
