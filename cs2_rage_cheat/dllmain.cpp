// dllmain.cpp : 定义 DLL 应用程序的入口点。
#include "pch.h"
#include<d3d11.h>
#pragma comment(lib, "d3d11.lib")
#include"minhook/minhook.h"
#include"imgui_d11/imgui.h"
#include"imgui_d11/imgui_impl_dx11.h"
#include"imgui_d11/imgui_impl_win32.h"
#include "game/Game.h"
#include"hooks/input_system.h"
#include"game//hook_manager.h"
#include"sdk/cvar.h"















uintptr_t __stdcall init_main(const HMODULE h_module) {
	game = new Game();
	game->base = h_module;
    game->init();
	sdk::init_cvar();
	
	static auto enwndcall = [](HWND handle, LPARAM lParam) -> BOOL CALLBACK
		{
			const auto MainWindow = [handle]()
				{
					return GetWindow(handle, GW_OWNER) == nullptr &&
						IsWindowVisible(handle) && handle != GetConsoleWindow();
				};

			DWORD nPID = 0;
			GetWindowThreadProcessId(handle, &nPID);

			if (GetCurrentProcessId() != nPID || !MainWindow())
				return TRUE;

			*reinterpret_cast<HWND*>(lParam) = handle;
			return FALSE;
		};
	while (game->hWindow == nullptr)
	{
		EnumWindows(enwndcall, reinterpret_cast<LPARAM>(&game->hWindow));
		::Sleep(100U);
	}

	game->pOldWndProc = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(game->hWindow, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(wnd_proc)));
	HookManager* hookManager = new HookManager();
	hookManager->init(*game);
	OutputDebugStringA("[CS2]: init: done.\n");
    return 0;
}
BOOL APIENTRY DllMain( HMODULE hModule,
                       DWORD  ul_reason_for_call,
                       LPVOID lpReserved
                     )
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
    {
        DisableThreadLibraryCalls(hModule);
        auto current_process = GetCurrentProcess();
        auto priority_class = GetPriorityClass(current_process);
        if (priority_class != HIGH_PRIORITY_CLASS
            && priority_class != REALTIME_PRIORITY_CLASS)
            SetPriorityClass(current_process, HIGH_PRIORITY_CLASS);
        CreateThread(NULL, NULL, reinterpret_cast<LPTHREAD_START_ROUTINE>(init_main), hModule, NULL, NULL);
		break;
    }
    case DLL_THREAD_ATTACH:
		break;
    case DLL_THREAD_DETACH:
		break;
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}

