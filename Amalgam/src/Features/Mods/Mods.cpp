#include "Mods.h"

#include "../ImGui/Menu/Menu.h"

#include <filesystem>
#include <fstream>
#include <windows.h>

namespace
{
	constexpr const char* s_szMarker = "amalgam_mod.marker";
	constexpr int s_iOutputFlags = OUTPUT_CONSOLE | OUTPUT_TOAST | OUTPUT_MENU | OUTPUT_DEBUG;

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

	void Install(const std::string& sSource, const std::string& sTarget)
	{
		auto tCustom = GetCustomPath();
		if (tCustom.empty())
		{
			SDK::Output("Mods", "TF2 custom folder not found", ERROR_COLOR, s_iOutputFlags, ICON_MD_CANCEL);
			return;
		}
		if (!std::filesystem::exists(sSource))
		{
			SDK::Output("Mods", std::format("Mod source missing: {}", sSource).c_str(), ERROR_COLOR, s_iOutputFlags, ICON_MD_CANCEL);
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
			std::filesystem::copy(sSource, tTarget, std::filesystem::copy_options::recursive | std::filesystem::copy_options::overwrite_existing);
			std::ofstream tMarker(tTarget / s_szMarker);
			tMarker << sSource;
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

void CMods::Initialize()
{
	if (!m_vMods.empty())
		return;

	struct ModDef_t
	{
		const char* s_szName;
		const char* s_szAuthor;
		const char* s_szDescription;
		const char* s_szSource;
		const char* s_szTarget;
	};

	static const std::vector<ModDef_t> vMods = {
		{ "Teto 2Donks",  "teto",   "Double donk hit sound with effect",        R"(C:\Users\hvh31\Downloads\teto_2donks\teto 2donks)",                         "teto 2donks" },
		{ "Jane Sapper",  "jane",   "Jane sapper model, sounds and materials",  R"(C:\Users\hvh31\Downloads\janesapper_mod_sfw_\janesapper_mod(SFW))",          "jane sapper sfw" },
		{ "Jane Disguise", "jane",  "Spy disguise kit replacement",             R"(C:\Users\hvh31\Downloads\jane_disguisekit_e47d8\Jane_disguisekit)",           "jane disguisekit" },
		{ "Paw Sleeves",  "unknown","Soldier sleeve and hand textures",         R"(C:\Users\hvh31\Downloads\paw\paw)",                                          "paw sleeves" }
	};

	for (const auto& tDef : vMods)
	{
		std::string sSource = tDef.s_szSource;
		std::string sTarget = tDef.s_szTarget;

		Add(tDef.s_szName, tDef.s_szAuthor, tDef.s_szDescription, "1.0",
			[sSource, sTarget]() { Install(sSource, sTarget); },
			[sTarget]() { Uninstall(sTarget); });

		m_vMods.back().m_bLoaded = IsInstalled(sTarget);
	}
}
