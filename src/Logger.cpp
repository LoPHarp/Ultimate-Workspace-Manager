#include "Logger.hpp"

#include <iostream>

using namespace std;

void Log(LogType Type, string_view ModuleName, string_view Message, source_location location)
{
	string StrType = "";
	bool showLocation = false;

	switch (Type)
	{
	case LogType::Success:
	{
		StrType = "[SUCCES]";
		break;
	}
	case LogType::Info:
	{
		StrType = "INFO";
		break;
	}
	case LogType::Warning:
	{
		StrType = "[WARNING]";
		showLocation = true;
		break;
	}
	case LogType::Error:
	{
		StrType = "[ERROR]";
		showLocation = true;
		break;
	}
	default:
	{
		StrType = "[Unknown TYPE]";
		showLocation = true;
		break;
	}
	}
	std::cout << "[" << StrType << "] [" << ModuleName << "] \"" << Message << "\"";

	if(showLocation && location.file_name()[0] != '\0')
		std::cout << location.file_name() << "::" << location.function_name() << ":" << location.line();

	std::cout << endl;
}