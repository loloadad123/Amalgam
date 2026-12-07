#pragma once
#include "../../SDK/SDK.h"

#include <functional>
#include <string>
#include <utility>
#include <vector>

struct Mod_t
{
	std::string m_sName;
	std::string m_sAuthor;
	std::string m_sDescription;
	std::string m_sVersion;

	std::function<void()> m_fOnLoad;
	std::function<void()> m_fOnUnload;

	bool m_bLoaded = false;
};

class CMods
{
public:
	void Initialize();

	void Add(std::string sName, std::string sAuthor, std::string sDescription, std::string sVersion, std::function<void()> fOnLoad, std::function<void()> fOnUnload = {});

	void Load(size_t iIndex);
	void Unload(size_t iIndex);

	std::vector<Mod_t> m_vMods = {};
};

ADD_FEATURE(CMods, Mods);
