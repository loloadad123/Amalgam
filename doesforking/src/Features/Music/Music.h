#pragma once
#include "../../SDK/SDK.h"

#include <string>
#include <vector>

struct Track_t
{
	std::string m_sName;
	std::string m_sPath;
};

class CMusic
{
public:
	void Initialize();
	void Refresh();

	void Play(size_t iIndex);
	void Stop();
	void Next();
	void Prev();
	void Update();

	std::vector<Track_t> m_vTracks = {};
	size_t m_iCurrent = 0;
	bool m_bPlaying = false;
};

ADD_FEATURE(CMusic, Music);
