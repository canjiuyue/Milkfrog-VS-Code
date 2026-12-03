#pragma once
struct Options
{
	bool auto_fire = false;
	float volume = 100;
	int show_gametick = false;
};

inline Options g_Options;

void Load_Options(const char* &path){}
void Save_Options(const char* &path){}