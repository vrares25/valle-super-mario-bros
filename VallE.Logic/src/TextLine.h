#pragma once

#include <istream>
#include <string>

namespace valle
{
	// std::getline that also drops the '\r' of the \r\n line ends files saved on Windows have.
	inline bool ReadTextLine(std::istream& stream, std::string& line)
	{
		if (!std::getline(stream, line))
		{
			return false;
		}
		if (!line.empty() && line.back() == '\r')
		{
			line.pop_back();
		}
		return true;
	}
} // namespace valle
