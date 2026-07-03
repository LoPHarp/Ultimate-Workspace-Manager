#pragma once

#include <string_view>
#include <source_location>

enum class LogType
{
	Success,
	Info,
	Warning,
	Error
};

void Log(LogType Type, std::string_view ModuleName, std::string_view Message, std::source_location location = std::source_location::current());