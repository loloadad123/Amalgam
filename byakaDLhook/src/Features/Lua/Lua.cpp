#include "Lua.h"

#include "../../../include/lua/src/lua.hpp"

#include <algorithm>
#include <filesystem>

namespace
{
	constexpr const char* s_szPlayerMeta = "byakaDLhook.Player";

	extern "C" IMAGE_DOS_HEADER __ImageBase;

	std::filesystem::path GetLuaPath()
	{
		HMODULE hModule = nullptr;
		GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>(&__ImageBase), &hModule);
		if (hModule)
		{
			char szPath[MAX_PATH] = {};
			if (GetModuleFileNameA(hModule, szPath, MAX_PATH))
			{
				std::filesystem::path tDir = std::filesystem::path(szPath).parent_path();

				std::filesystem::path tPath = tDir / "lua";
				if (std::filesystem::exists(tPath))
					return tPath;

				std::filesystem::path tParent = tDir.parent_path() / "lua";
				if (std::filesystem::exists(tParent))
					return tParent;
			}
		}

		std::filesystem::path tWorking = std::filesystem::current_path() / "byakaDLhook" / "lua";
		if (std::filesystem::exists(tWorking))
			return tWorking;

		std::filesystem::path tLocal = std::filesystem::current_path() / "lua";
		if (std::filesystem::exists(tLocal))
			return tLocal;

		return {};
	}

	CTFPlayer* ToPlayer(lua_State* L, int iIndex)
	{
		auto pp = static_cast<CTFPlayer**>(luaL_checkudata(L, iIndex, s_szPlayerMeta));
		return pp ? *pp : nullptr;
	}

	void PushPlayer(lua_State* L, CTFPlayer* pPlayer)
	{
		auto pp = static_cast<CTFPlayer**>(lua_newuserdata(L, sizeof(CTFPlayer*)));
		*pp = pPlayer;
		luaL_getmetatable(L, s_szPlayerMeta);
		lua_setmetatable(L, -2);
	}

	void PushVec(lua_State* L, const Vec3& vVec)
	{
		lua_pushnumber(L, vVec.x);
		lua_pushnumber(L, vVec.y);
		lua_pushnumber(L, vVec.z);
	}

	int l_Player_IsAlive(lua_State* L)
	{
		auto pPlayer = ToPlayer(L, 1);
		lua_pushboolean(L, pPlayer && pPlayer->IsAlive());
		return 1;
	}

	int l_Player_GetHealth(lua_State* L)
	{
		auto pPlayer = ToPlayer(L, 1);
		lua_pushinteger(L, pPlayer ? pPlayer->m_iHealth() : 0);
		return 1;
	}

	int l_Player_IsOnGround(lua_State* L)
	{
		auto pPlayer = ToPlayer(L, 1);
		lua_pushboolean(L, pPlayer && (pPlayer->m_hGroundEntity() || pPlayer->IsOnGround()));
		return 1;
	}

	int l_Player_GetOrigin(lua_State* L)
	{
		auto pPlayer = ToPlayer(L, 1);
		PushVec(L, pPlayer ? pPlayer->GetAbsOrigin() : Vec3());
		return 3;
	}

	int l_Player_GetEye(lua_State* L)
	{
		auto pPlayer = ToPlayer(L, 1);
		PushVec(L, pPlayer ? pPlayer->GetEyePosition() : Vec3());
		return 3;
	}

	int l_Player_GetVelocity(lua_State* L)
	{
		auto pPlayer = ToPlayer(L, 1);
		PushVec(L, pPlayer ? pPlayer->m_vecVelocity() : Vec3());
		return 3;
	}

	int l_Print(lua_State* L)
	{
		std::string sMessage;
		int iArgs = lua_gettop(L);
		for (int i = 1; i <= iArgs; i++)
		{
			const char* sArg = lua_tostring(L, i);
			if (!sArg)
				sArg = luaL_tolstring(L, i, nullptr);
			if (i > 1)
				sMessage += " ";
			sMessage += sArg;
		}

		SDK::Output("Lua", sMessage.c_str(), INFO_COLOR, OUTPUT_CONSOLE | OUTPUT_TOAST | OUTPUT_MENU | OUTPUT_DEBUG, ICON_MD_CODE);
		return 0;
	}

	int l_GetLocal(lua_State* L)
	{
		auto pLocal = H::Entities.GetLocal();
		if (!pLocal)
		{
			lua_pushnil(L);
			return 1;
		}
		PushPlayer(L, pLocal);
		return 1;
	}

	int l_GetTargets(lua_State* L)
	{
		lua_newtable(L);
		int iIndex = 1;
		for (auto pEntity : H::Entities.GetGroup(EntityEnum::PlayerEnemy))
		{
			auto pPlayer = pEntity ? pEntity->As<CTFPlayer>() : nullptr;
			if (!pPlayer || pPlayer->IsDormant() || !pPlayer->IsAlive())
				continue;

			PushPlayer(L, pPlayer);
			lua_rawseti(L, -2, iIndex++);
		}
		return 1;
	}

	int l_SetAngles(lua_State* L)
	{
		if (!G::CurrentUserCmd)
			return 0;

		G::CurrentUserCmd->viewangles = {
			float(luaL_checknumber(L, 1)),
			float(luaL_checknumber(L, 2)),
			float(luaL_optnumber(L, 3, 0.f))
		};
		return 0;
	}

	int l_AimAt(lua_State* L)
	{
		auto pLocal = H::Entities.GetLocal();
		if (!pLocal || !G::CurrentUserCmd)
			return 0;

		Vec3 vTarget = {
			float(luaL_checknumber(L, 1)),
			float(luaL_checknumber(L, 2)),
			float(luaL_checknumber(L, 3))
		};
		Vec3 vAngles = Math::CalcAngle(pLocal->GetEyePosition(), vTarget);
		G::CurrentUserCmd->viewangles = vAngles;
		return 0;
	}

	int l_GetButtons(lua_State* L)
	{
		lua_pushinteger(L, G::CurrentUserCmd ? G::CurrentUserCmd->buttons : 0);
		return 1;
	}

	int l_AddButtons(lua_State* L)
	{
		if (G::CurrentUserCmd)
			G::CurrentUserCmd->buttons |= int(luaL_checkinteger(L, 1));
		return 0;
	}

	int l_RemoveButtons(lua_State* L)
	{
		if (G::CurrentUserCmd)
			G::CurrentUserCmd->buttons &= ~int(luaL_checkinteger(L, 1));
		return 0;
	}

	int l_GetTickCount(lua_State* L)
	{
		lua_pushinteger(L, I::GlobalVars ? I::GlobalVars->tickcount : 0);
		return 1;
	}

	int l_GetTime(lua_State* L)
	{
		lua_pushnumber(L, I::GlobalVars ? I::GlobalVars->curtime : 0.f);
		return 1;
	}

	void RegisterBindings(lua_State* L)
	{
		luaL_newmetatable(L, s_szPlayerMeta);
		lua_pushvalue(L, -1);
		lua_setfield(L, -2, "__index");

		lua_pushcfunction(L, l_Player_IsAlive); lua_setfield(L, -2, "IsAlive");
		lua_pushcfunction(L, l_Player_GetHealth); lua_setfield(L, -2, "GetHealth");
		lua_pushcfunction(L, l_Player_IsOnGround); lua_setfield(L, -2, "IsOnGround");
		lua_pushcfunction(L, l_Player_GetOrigin); lua_setfield(L, -2, "GetOrigin");
		lua_pushcfunction(L, l_Player_GetEye); lua_setfield(L, -2, "GetEye");
		lua_pushcfunction(L, l_Player_GetVelocity); lua_setfield(L, -2, "GetVelocity");
		lua_pop(L, 1);

		lua_pushcfunction(L, l_Print); lua_setglobal(L, "Print");
		lua_pushcfunction(L, l_GetLocal); lua_setglobal(L, "GetLocal");
		lua_pushcfunction(L, l_GetTargets); lua_setglobal(L, "GetTargets");
		lua_pushcfunction(L, l_SetAngles); lua_setglobal(L, "SetAngles");
		lua_pushcfunction(L, l_AimAt); lua_setglobal(L, "AimAt");
		lua_pushcfunction(L, l_GetButtons); lua_setglobal(L, "GetButtons");
		lua_pushcfunction(L, l_AddButtons); lua_setglobal(L, "AddButtons");
		lua_pushcfunction(L, l_RemoveButtons); lua_setglobal(L, "RemoveButtons");
		lua_pushcfunction(L, l_GetTickCount); lua_setglobal(L, "GetTickCount");
		lua_pushcfunction(L, l_GetTime); lua_setglobal(L, "GetTime");
	}
}

void CLua::Shutdown()
{
	for (auto& tScript : m_vScripts)
	{
		if (tScript.m_pState)
			lua_close(tScript.m_pState);
		tScript.m_pState = nullptr;
	}
	m_vScripts.clear();
}

void CLua::Refresh()
{
	Shutdown();
	m_sLastError.clear();

	auto tPath = GetLuaPath();
	if (tPath.empty())
	{
		m_sLastError = "lua folder not found";
		return;
	}

	std::error_code tError;
	for (const auto& tEntry : std::filesystem::directory_iterator(tPath, tError))
	{
		if (tError || !tEntry.is_regular_file(tError))
			continue;
		if (tEntry.path().extension().string() != ".lua")
			continue;

		lua_State* L = luaL_newstate();
		if (!L)
			continue;

		luaL_openlibs(L);
		RegisterBindings(L);

		if (luaL_dofile(L, tEntry.path().string().c_str()) != LUA_OK)
		{
			const char* sError = lua_tostring(L, -1);
			m_sLastError = std::format("{}: {}", tEntry.path().filename().string(), sError ? sError : "load failed");
			lua_close(L);
			continue;
		}

		m_vScripts.push_back({ tEntry.path().filename().string(), tEntry.path().string(), L, true });
	}

	std::sort(m_vScripts.begin(), m_vScripts.end(), [](const LuaScript_t& a, const LuaScript_t& b)
	{
		return a.m_sName < b.m_sName;
	});
}

void CLua::Initialize()
{
	Refresh();
}

void CLua::OnCreateMove(CTFPlayer* pLocal, CTFWeaponBase* pWeapon, CUserCmd* pCmd)
{
	if (!m_bEnabled)
		return;

	for (auto& tScript : m_vScripts)
	{
		if (!tScript.m_pState)
			continue;

		lua_State* L = tScript.m_pState;
		lua_pushinteger(L, I::GlobalVars ? I::GlobalVars->tickcount : 0);
		lua_setglobal(L, "tick");
		lua_pushnumber(L, I::GlobalVars ? I::GlobalVars->curtime : 0.f);
		lua_setglobal(L, "time");

		lua_getglobal(L, "OnCreateMove");
		if (!lua_isfunction(L, -1))
		{
			lua_pop(L, 1);
			continue;
		}

		if (lua_pcall(L, 0, 0, 0) != LUA_OK)
		{
			const char* sError = lua_tostring(L, -1);
			m_sLastError = std::format("{}: {}", tScript.m_sName, sError ? sError : "runtime error");
			lua_pop(L, 1);
		}
	}
}
