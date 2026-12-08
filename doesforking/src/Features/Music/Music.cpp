#include "Music.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <windows.h>
#include <mciapi.h>

#pragma comment(lib, "winmm.lib")

namespace
{
	constexpr const char* s_szAlias = "doesforkingmusic";

	extern "C" IMAGE_DOS_HEADER __ImageBase;

	std::filesystem::path GetMusicPath()
	{
		HMODULE hModule = nullptr;
		GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>(&__ImageBase), &hModule);
		if (hModule)
		{
			char szPath[MAX_PATH] = {};
			if (GetModuleFileNameA(hModule, szPath, MAX_PATH))
			{
				std::filesystem::path tDir = std::filesystem::path(szPath).parent_path();

				std::filesystem::path tPath = tDir / "music";
				if (std::filesystem::exists(tPath))
					return tPath;

				std::filesystem::path tParent = tDir.parent_path() / "music";
				if (std::filesystem::exists(tParent))
					return tParent;
			}
		}

		std::filesystem::path tWorking = std::filesystem::current_path() / "doesforking" / "music";
		if (std::filesystem::exists(tWorking))
			return tWorking;

		if (const char* szProfile = std::getenv("USERPROFILE"))
		{
			std::filesystem::path tProfile = std::filesystem::path(szProfile)
				/ L"Documents"
				/ L"\u041F\u0440\u043E\u0435\u043A\u0442 \u043F\u043E \u0443\u043C\u043E\u043B\u0447\u0430\u043D\u0438\u044E"
				/ "doesforking" / "music";
			if (std::filesystem::exists(tProfile))
				return tProfile;
		}

		std::filesystem::path tLocal = std::filesystem::current_path() / "music";
		if (std::filesystem::exists(tLocal))
			return tLocal;

		return {};
	}

	void Send(const char* sFormat, ...)
	{
		char szCommand[1024] = {};
		va_list args;
		va_start(args, sFormat);
		vsnprintf(szCommand, sizeof(szCommand), sFormat, args);
		va_end(args);

		mciSendStringA(szCommand, nullptr, 0, nullptr);
	}
}

void CMusic::Initialize()
{
	Refresh();
}

void CMusic::Refresh()
{
	Stop();
	m_vTracks.clear();

	auto tPath = GetMusicPath();
	if (tPath.empty())
	{
		SDK::Output("Music", "Music folder not found - put it next to the DLL", ERROR_COLOR,
			OUTPUT_CONSOLE | OUTPUT_TOAST | OUTPUT_MENU | OUTPUT_DEBUG, ICON_MD_CANCEL);
		return;
	}

	std::error_code tError;
	for (const auto& tEntry : std::filesystem::directory_iterator(tPath, tError))
	{
		if (tError || !tEntry.is_regular_file(tError))
			continue;

		std::string sExt = tEntry.path().extension().string();
		std::transform(sExt.begin(), sExt.end(), sExt.begin(), ::tolower);
		if (sExt != ".mp3" && sExt != ".wav" && sExt != ".ogg" && sExt != ".m4a" && sExt != ".aac")
			continue;

		m_vTracks.push_back({ tEntry.path().filename().string(), tEntry.path().string() });
	}

	std::sort(m_vTracks.begin(), m_vTracks.end(), [](const Track_t& a, const Track_t& b)
	{
		return a.m_sName < b.m_sName;
	});

	m_iCurrent = 0;
}

void CMusic::Play(size_t iIndex)
{
	if (m_vTracks.empty())
		return;

	Stop();
	m_iCurrent = iIndex % m_vTracks.size();

	const std::string& sPath = m_vTracks[m_iCurrent].m_sPath;
	if (mciSendStringA(std::format("open \"{}\" type mpegaudio alias {}", sPath, s_szAlias).c_str(), nullptr, 0, nullptr) != 0)
	{
		if (mciSendStringA(std::format("open \"{}\" alias {}", sPath, s_szAlias).c_str(), nullptr, 0, nullptr) != 0)
			return;
	}

	Send("play {}", s_szAlias);
	m_bPlaying = true;
}

void CMusic::Stop()
{
	if (!m_bPlaying)
		return;

	Send("stop {}", s_szAlias);
	Send("close {}", s_szAlias);
	m_bPlaying = false;
}

void CMusic::Next()
{
	if (m_vTracks.empty())
		return;
	Play((m_iCurrent + 1) % m_vTracks.size());
}

void CMusic::Prev()
{
	if (m_vTracks.empty())
		return;
	Play((m_iCurrent + m_vTracks.size() - 1) % m_vTracks.size());
}

void CMusic::Update()
{
	if (!m_bPlaying || m_vTracks.empty())
		return;

	char szMode[64] = {};
	mciSendStringA(std::format("status {} mode", s_szAlias).c_str(), szMode, sizeof(szMode), nullptr);
	if (std::string(szMode) == "stopped")
		Next();
}
