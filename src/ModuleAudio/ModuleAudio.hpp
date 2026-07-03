#pragma once

enum class Output
{
	Base,
	Headphones,
	Speakers
};

enum class Input
{
	Base,
	UseFilter,
	NoFilter
};

class ModuleAudio
{
public:
	static ModuleAudio& GetInstance();
	ModuleAudio(const ModuleAudio&) = delete;
	ModuleAudio& operator=(const ModuleAudio&) = delete;
	void ChangeOutput();

private:
	ModuleAudio() = default;
	~ModuleAudio() = default;

};