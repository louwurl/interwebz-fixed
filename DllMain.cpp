////////////////////////////////
/*
SOURCE Base by rifk kolo & gt3x
CREDITS: floesen,outline,inurface
Init - 22.08-2014
*/
///////////////////////////////
#include "DllMain.h"

CValve g_Valve;

EXTERN_C IMAGE_DOS_HEADER __ImageBase;

static HMODULE DllBaseAddress() // works with manually mapped dlls (will get us our HMODULE)
{
	MEMORY_BASIC_INFORMATION info;
	size_t len = VirtualQueryEx(GetCurrentProcess(), (void*)DllBaseAddress, &info, sizeof(info));
	Assert(len == sizeof(info));
	return len ? (HMODULE)info.AllocationBase : NULL;
}

#include "CHooks.h"

void InitDllThread(void* ptr)
{
	for(int i = 0; i < 300; ++i)
	{
		if(GetModuleHandleA("client.dll") && GetModuleHandleA("engine.dll"))
			break;

		Sleep(100);
	}

	g_Valve.initSDK();

	g_NetworkedVariableManager.Init();

#ifdef DEBUGMODE
	Base::Debug::LOG("Netvars initialized");
#endif

	Base::Hooks::Init();

#ifdef DEBUGMODE
	Base::Debug::LOG("Bypass hooks initialized");
#endif

	g_pClientVMT.bInitialize((PDWORD*)g_Valve.pClient);
	dwOriginCreateMove = g_pClientVMT.dwGetMethodAddress(22);
	g_pClientVMT.dwHookMethod((DWORD)hkdCreateMove, 22);

	g_Valve.pInput = *( ValveSDK::CInput** )( Base::Utils::PatternSearch(/*client*/XorStr<0x41, 7, 0xAFB21C5E>( "\x22\x2E\x2A\x21\x2B\x32" + 0xAFB21C5E ).s, ( PBYTE )"\xB9\x00\x00\x00\x00\xF3\x0F\x11\x04\x24\xFF\x50\x10", /*x????xxxxxxxx*/XorStr<0x08, 14, 0x17B34CA9>( "\x70\x36\x35\x34\x33\x75\x76\x77\x68\x69\x6A\x6B\x6C" + 0x17B34CA9 ).s, 0, 0 ) + 1 );

#ifdef DEBUGMODE
	char szDebugString[1024];
	sprintf(szDebugString, "g_pInput: 0x%08X ", (DWORD)g_Valve.pInput);
	Base::Debug::LOG(szDebugString);
#endif

	g_pInputVMT.bInitialize((PDWORD*)g_Valve.pInput);
	g_pInputVMT.dwHookMethod((DWORD)hkdGetUserCmd, 8);

#ifdef DEBUGMODE
	Base::Debug::LOG("hooked GetUserCmd...");
#endif

#ifdef DEBUGMODE
	Base::Debug::LOG("hooked CreateMove...");
#endif

	g_pClientVMT.dwHookMethod((DWORD)hkdFrameStageNotify, 37);

#ifdef DEBUGMODE
	Base::Debug::LOG("hooked FrameStageNotify");
#endif

	g_pClientVMT.dwHookMethod((DWORD)hkdIN_KeyEvent, 21);

#ifdef DEBUGMODE
	Base::Debug::LOG("hooked IN_KeyEvent");
#endif

	g_pPredictionVMT.bInitialize((PDWORD*)g_Valve.pPred);
	g_pPredictionVMT.dwHookMethod((DWORD)hkdRunCommand, 19);

#ifdef DEBUGMODE
	sprintf(szDebugString,"runcommand: 0x%X",g_pPredictionVMT.dwGetMethodAddress(19));
	Base::Debug::LOG(szDebugString);
#endif

#ifdef DEBUGMODE
	Base::Debug::LOG("hooked RunCommand");
#endif

	g_pPredictionVMT.dwHookMethod((DWORD)hkdFinishMove, 21);

#ifdef DEBUGMODE
	Base::Debug::LOG("hooked FinishMove");
#endif

	g_pModelRenderVMT.bInitialize((PDWORD*)g_Valve.pModelRender);
	g_pModelRenderVMT.dwHookMethod((DWORD)hkdDrawModelExecute, 21);

#ifdef DEBUGMODE
	Base::Debug::LOG("hooked DrawModelExecute");
#endif

	g_pPanelVMT.bInitialize((PDWORD*)g_Valve.pPanel);
	g_pPanelVMT.dwHookMethod((DWORD)hkdPaintTraverse, 41);

#ifdef DEBUGMODE
	Base::Debug::LOG("hooked PaintTraverse");
#endif

	g_pSurfaceVMT.bInitialize( ( PDWORD* )g_Valve.pSurface );
	g_pSurfaceVMT.dwHookMethod( ( DWORD )hkdLockCursor, 67 );

#ifdef DEBUGMODE
	Base::Debug::LOG( "hooked LockCursor" );
#endif

	// FireEvent inline hook in Base::Hooks::Init() — no AddListener (AntiDLL).

	/*
	char path[260];
	HMODULE hm = NULL;

	if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
		GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		(LPCSTR)&DllBaseAddress,
		&hm))
	{
		int ret = GetLastError();
		fprintf(stderr, "GetModuleHandle returned %d\n", ret);
	}

	char strDLLPath1[MAX_PATH];
	//::GetModuleFileNameA(hm, strDLLPath1, _MAX_PATH);
	//LoadConfig(strDLLPath1);
	*/
}

/*void unhookThread(LPARAM lpParam)
{
	HMODULE hModule = (HMODULE)lpParam;
	while (true)
	{
		if (GetAsyncKeyState(VK_NUMPAD9) & 1)
		{
			Sleep(1000);

			g_pClientVMT.UnHook();
			g_pPredictionVMT.UnHook();
			g_pPanelVMT.UnHook();

			Sleep(2000);

			FreeConsole();
			SendMessage(FindWindow(0, "DebugMessages"), WM_CLOSE, NULL, NULL);

			FreeLibraryAndExitThread(hModule, 0);
		}
	}
}*/

#include "ReflectiveLoader.h"
#include "ReflectiveDLLInjection.h"

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD dwReason, LPVOID lpReserved)
{
	if(dwReason == DLL_PROCESS_ATTACH)
	{
#ifdef DEBUGMODE
		Base::Debug::AttachDebugConsole();
#endif
		CreateThread(NULL, NULL, (LPTHREAD_START_ROUTINE)InitDllThread, hinstDLL, NULL, NULL);

		g_CVARS.Init(hinstDLL);

		g_CVARS.SetDefaultConfig();

		//g_CVARS.CvarList[Triggerbot] = 0;

		/*HW_PROFILE_INFO hwProfileInfo;

		GetCurrentHwProfile(&hwProfileInfo);

		char szFile[2048];
		sprintf(szFile,"%s\\hwid.txt",g_CVARS.szIniFilePath);

		std::ofstream fNew(szFile,std::ios::app);
		fNew.write(hwProfileInfo.szHwProfileGuid,strlen(hwProfileInfo.szHwProfileGuid));
		fNew.close();*/

		//HandleConfig("flick.ini",LoadConfig);
	}
	else if(dwReason == DLL_QUERY_HMODULE && lpReserved != NULL)
		*(HMODULE*)lpReserved = hinstDLL;

	return TRUE;
}