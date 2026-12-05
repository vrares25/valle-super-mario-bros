#include "KeyValueFile.h"

#include <algorithm>
#include <charconv>
#include <fstream>
#include <stdexcept>
#include <system_error>

#include "TextLine.h"

namespace valle
{
	KeyValueFile KeyValueFile::Load(const std::filesystem::path& path)
	{
		KeyValueFile file;
		std::ifstream stream(path);
		std::string line;
		while (ReadTextLine(stream, line))
		{
			const std::size_t equalsSign = line.find('=');
			if (equalsSign == std::string::npos || equalsSign == 0)
			{
				continue;
			}
			file.m_values[line.substr(0, equalsSign)] = line.substr(equalsSign + 1);
		}
		return file;
	}

	void KeyValueFile::Save(const std::filesystem::path& path) const
	{
		std::error_code error;
		if (path.has_parent_path())
		{
			std::filesystem::create_directories(path.parent_path(), error);
		}
		std::filesystem::path temporaryPath = path;
		temporaryPath += ".tmp";
		{
			std::ofstream stream(temporaryPath, std::ios::trunc);
			stream << VersionKey << '=' << CurrentVersion << '\n';
			for (const auto& [key, value] : m_values)
			{
				if (key != VersionKey)
				{
					stream << key << '=' << value << '\n';
				}
			}
			stream.flush();
			if (!stream)
			{
				throw std::runtime_error("Cannot write " + temporaryPath.string());
			}
		}
		std::filesystem::rename(temporaryPath, path, error);
		if (error)
		{
			std::filesystem::remove(temporaryPath, error);
			throw std::runtime_error("Cannot replace " + path.string());
		}
	}

	int KeyValueFile::GetVersion() const
	{
		return GetInt(VersionKey, 0);
	}

	std::optional<std::string> KeyValueFile::Get(const std::string& key) const
	{
		const auto found = m_values.find(key);
		return found == m_values.end() ? std::nullopt : std::optional<std::string>(found->second);
	}

	std::string KeyValueFile::GetString(const std::string& key, const std::string& defaultValue) const
	{
		return Get(key).value_or(defaultValue);
	}

	int KeyValueFile::GetInt(const std::string& key, int defaultValue) const
	{
		const std::optional<std::string> text = Get(key);
		if (!text)
		{
			return defaultValue;
		}
		int value = 0;
		const auto [end, error] = std::from_chars(text->data(), text->data() + text->size(), value);
		return error == std::errc() && end == text->data() + text->size() ? value : defaultValue;
	}

	bool KeyValueFile::GetBool(const std::string& key, bool defaultValue) const
	{
		const std::optional<std::string> text = Get(key);
		if (text == "true")
		{
			return true;
		}
		return text == "false" ? false : defaultValue;
	}

	void KeyValueFile::Set(const std::string& key, const std::string& value)
	{
		std::string singleLine = value;
		std::ranges::replace(singleLine, '\n', ' ');
		std::ranges::replace(singleLine, '\r', ' ');
		m_values[key] = singleLine;
	}

	void KeyValueFile::SetInt(const std::string& key, int value)
	{
		m_values[key] = std::to_string(value);
	}

	void KeyValueFile::SetBool(const std::string& key, bool value)
	{
		m_values[key] = value ? "true" : "false";
	}
} // namespace valle
