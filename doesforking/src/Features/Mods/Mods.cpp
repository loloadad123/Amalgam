#include "Mods.h"

#include "../ImGui/Menu/Menu.h"

#include <filesystem>
#include <fstream>
#include <windows.h>

namespace
{
	extern "C" IMAGE_DOS_HEADER __ImageBase;

	constexpr const char* s_szMarker = "doesforking_mod.marker";
	constexpr int s_iOutputFlags = OUTPUT_CONSOLE | OUTPUT_TOAST | OUTPUT_MENU | OUTPUT_DEBUG;

	std::filesystem::path GetModsPath()
	{
		HMODULE hModule = nullptr;
		GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>(&__ImageBase), &hModule);
		if (hModule)
		{
			char szPath[MAX_PATH] = {};
			if (GetModuleFileNameA(hModule, szPath, MAX_PATH))
			{
				std::filesystem::path tDir = std::filesystem::path(szPath).parent_path();

				std::filesystem::path tPath = tDir / "mods";
				if (std::filesystem::exists(tPath))
					return tPath;

				std::filesystem::path tParent = tDir.parent_path() / "mods";
				if (std::filesystem::exists(tParent))
					return tParent;
			}
		}

		std::filesystem::path tWorking = std::filesystem::current_path() / "doesforking" / "mods";
		if (std::filesystem::exists(tWorking))
			return tWorking;

		std::filesystem::path tLegacy = std::filesystem::current_path() / "Amalgam" / "mods";
		if (std::filesystem::exists(tLegacy))
			return tLegacy;

		std::filesystem::path tLocal = std::filesystem::current_path() / "mods";
		if (std::filesystem::exists(tLocal))
			return tLocal;

		return {};
	}

	std::filesystem::path GetCustomPath()
	{
		HKEY hKey = nullptr;
		char szPath[512] = {};
		DWORD dwSize = sizeof(szPath);

		if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Valve\\Steam", 0, KEY_READ, &hKey) == ERROR_SUCCESS)
		{
			LSTATUS tStatus = RegQueryValueExA(hKey, "SteamPath", nullptr, nullptr, reinterpret_cast<LPBYTE>(szPath), &dwSize);
			RegCloseKey(hKey);

			if (tStatus == ERROR_SUCCESS)
			{
				std::filesystem::path tPath = std::filesystem::path(szPath) / "steamapps" / "common" / "Team Fortress 2" / "tf" / "custom";
				if (std::filesystem::exists(tPath.parent_path()))
					return tPath;
			}
		}

		std::filesystem::path tFallback = std::filesystem::current_path() / "tf" / "custom";
		if (std::filesystem::exists(tFallback.parent_path()))
			return tFallback;

		return {};
	}

	bool IsInstalled(const std::string& sTarget)
	{
		auto tPath = GetCustomPath();
		return !tPath.empty() && std::filesystem::exists(tPath / sTarget / s_szMarker);
	}

	void Install(const std::string& sFolder, const std::string& sTarget)
	{
		auto tCustom = GetCustomPath();
		if (tCustom.empty())
		{
			SDK::Output("Mods", "TF2 custom folder not found", ERROR_COLOR, s_iOutputFlags, ICON_MD_CANCEL);
			return;
		}

		auto tModsPath = GetModsPath();
		if (tModsPath.empty())
		{
			SDK::Output("Mods", "mods folder not found next to DLL or in doesforking folder", ERROR_COLOR, s_iOutputFlags, ICON_MD_CANCEL);
			return;
		}

		std::filesystem::path tSource = tModsPath / sFolder;
		if (!std::filesystem::exists(tSource))
		{
			SDK::Output("Mods", std::format("Mod source missing: {}", tSource.string()).c_str(), ERROR_COLOR, s_iOutputFlags, ICON_MD_CANCEL);
			return;
		}

		auto tTarget = tCustom / sTarget;
		if (std::filesystem::exists(tTarget))
		{
			SDK::Output("Mods", std::format("Already present: {}", sTarget).c_str(), ERROR_COLOR, s_iOutputFlags, ICON_MD_CANCEL);
			return;
		}

		try
		{
			std::filesystem::create_directories(tTarget);
			std::filesystem::copy(tSource, tTarget, std::filesystem::copy_options::recursive | std::filesystem::copy_options::overwrite_existing);
			std::ofstream tMarker(tTarget / s_szMarker);
			tMarker << sFolder;
		}
		catch (const std::exception& tError)
		{
			SDK::Output("Mods", tError.what(), ERROR_COLOR, s_iOutputFlags, ICON_MD_CANCEL);
			return;
		}

		SDK::Output("Mods", std::format("Installed {}", sTarget).c_str(), INFO_COLOR, s_iOutputFlags, ICON_MD_CHECK);
	}

	void Uninstall(const std::string& sTarget)
	{
		auto tCustom = GetCustomPath();
		auto tTarget = tCustom / sTarget;
		if (!std::filesystem::exists(tTarget / s_szMarker))
		{
			SDK::Output("Mods", std::format("Not installed by Mods: {}", sTarget).c_str(), ERROR_COLOR, s_iOutputFlags, ICON_MD_CANCEL);
			return;
		}

		try
		{
			std::filesystem::remove_all(tTarget);
		}
		catch (const std::exception& tError)
		{
			SDK::Output("Mods", tError.what(), ERROR_COLOR, s_iOutputFlags, ICON_MD_CANCEL);
			return;
		}

		SDK::Output("Mods", std::format("Removed {}", sTarget).c_str(), INFO_COLOR, s_iOutputFlags, ICON_MD_CHECK);
	}
}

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

void CMods::Initialize()
{
	if (!m_vMods.empty())
		return;

	struct ModDef_t
	{
		const char* s_szName;
		const char* s_szAuthor;
		const char* s_szDescription;
		const char* s_szFolder;
		const char* s_szTarget;
	};

	static const std::vector<ModDef_t> vMods = {
		{ "Teto 2Donks",   "teto",    "Double donk hit sound with effect",       "teto 2donks",     "teto 2donks" },
		{ "Jane Sapper",   "jane",    "Jane sapper model, sounds and materials", "jane sapper sfw", "jane sapper sfw" },
		{ "Jane Disguise", "jane",    "Spy disguise kit replacement",            "jane disguisekit","jane disguisekit" },
		{ "Paw Sleeves",   "unknown", "Soldier sleeve and hand textures",        "paw sleeves",     "paw sleeves" }
	};

	for (const auto& tDef : vMods)
	{
		std::string sFolder = tDef.s_szFolder;
		std::string sTarget = tDef.s_szTarget;

		Add(tDef.s_szName, tDef.s_szAuthor, tDef.s_szDescription, "1.0",
			[sFolder, sTarget]() { Install(sFolder, sTarget); },
			[sTarget]() { Uninstall(sTarget); });

		m_vMods.back().m_bLoaded = IsInstalled(sTarget);
	}
}
