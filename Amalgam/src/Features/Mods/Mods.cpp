#include "Mods.h"

#include "../ImGui/Menu/Menu.h"

void CMods::Add(std::string sName, std::string sAuthor, std::string sDescription, std::string sVersion, std::function<void()> fOnLoad, std::function<void()> fOnUnload)
{
	m_vMods.push_back({
		std::move(sName),
		std::move(sAuthor),
		std::move(sDescription),
		std::move(sVersion),
		std::move(fOnLoad),
		std::move(fOnUnload),
		false
	});
}

void CMods::Load(size_t iIndex)
{
	if (iIndex >= m_vMods.size())
		return;

	auto& tMod = m_vMods[iIndex];
	if (tMod.m_bLoaded)
		return;

	if (tMod.m_fOnLoad)
		tMod.m_fOnLoad();

	tMod.m_bLoaded = true;
	F::Menu.AddOutput("Mods", std::format("Loaded {}", tMod.m_sName).c_str(), INFO_COLOR);
}

void CMods::Unload(size_t iIndex)
{
	if (iIndex >= m_vMods.size())
		return;

	auto& tMod = m_vMods[iIndex];
	if (!tMod.m_bLoaded)
		return;

	if (tMod.m_fOnUnload)
		tMod.m_fOnUnload();

	tMod.m_bLoaded = false;
	F::Menu.AddOutput("Mods", std::format("Unloaded {}", tMod.m_sName).c_str(), INFO_COLOR);
}
