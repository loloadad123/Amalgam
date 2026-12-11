#pragma once
#include "../../SDK/SDK.h"

#include <string>
#include <vector>

struct lua_State;

struct LuaScript_t
{
	std::string m_sName;
	std::string m_sPath;
	lua_State* m_pState = nullptr;
	bool m_bLoaded = false;
};

class CLua
{
public:
	void Initialize();
	void Shutdown();
	void Refresh();
	void OnCreateMove(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CUserCmd* pCmd);

	bool m_bEnabled = true;
	std::vector<LuaScript_t> m_vScripts = {};
	std::string m_sLastError = {};
};

ADD_FEATURE(CLua, Lua);
