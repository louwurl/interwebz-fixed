#include "DllMain.h"
#include "CHooks.h"
#include "CGameEventManager.h"

extern "C" {
#include "minhook/minhook.h"
}

typedef char(__stdcall* InsecureBypassFn)(void);
static InsecureBypassFn oInsecureBypass = nullptr;

typedef bool(__thiscall* FireEventFn)(PVOID, ValveSDK::IGameEvent*);
static FireEventFn oFireEvent = nullptr;

static char __stdcall hkdInsecureBypass()
{
	return true;
}

static bool __stdcall hkdFireEvent(ValveSDK::IGameEvent* pEvent)
{
	gGameEventManager.FireGameEvent(pEvent);
	return oFireEvent(g_Valve.pGameEventManager, pEvent);
}

template<typename T>
static T GetVFunc(PVOID pClass, size_t uIndex)
{
	return (*static_cast<T**>(pClass))[uIndex];
}

bool Base::Hooks::Init()
{
	if(MH_Initialize() != MH_OK)
		return false;

	Base::Utils::GetModuleHandleSafe("engine.dll");

	static const char* pszInsecureSig = "56 8B 35 ? ? ? ? FF D6 68 ? ? ? ? 8B C8 8B 10 FF 52 2C 85 C0 75 2B FF D6 68 ? ? ? ? 8B C8 8B 10 FF 52 2C";
	PBYTE pInsecure = Base::Utils::FindPattern("engine.dll", pszInsecureSig);

	if(pInsecure)
		MH_CreateHook(pInsecure, &hkdInsecureBypass, (LPVOID*)&oInsecureBypass);

	if(g_Valve.pGameEventManager)
	{
		PVOID pFireEvent = GetVFunc<PVOID>(g_Valve.pGameEventManager, 9);
		if(pFireEvent)
			MH_CreateHook(pFireEvent, &hkdFireEvent, (LPVOID*)&oFireEvent);
	}

	MH_EnableHook(MH_ALL_HOOKS);
	return true;
}
