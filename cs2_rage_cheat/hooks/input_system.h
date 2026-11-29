#pragma once
#include<Windows.h>
#include"../game/hook_manager.h"
#include"../menu/Menu.h"
#include"../sdk/client_trace.h"
void unload();
inline void unload()
{
	OutputDebugStringA("[Fatality]: unloading.\n");
	HookManager* hook_manager = new HookManager();
	hook_manager->detach();
	std::this_thread::sleep_for(std::chrono::milliseconds(200));
	FreeLibraryAndExitThread(reinterpret_cast<HMODULE>(game->base), 0);
	
}
LONG_PTR wnd_proc(HWND wnd, UINT msg, WPARAM wparam, LPARAM lparam) {
	if (msg == WM_KEYDOWN && wparam == VK_END)
	{
		CreateThread(nullptr, 0,
			[](LPVOID) -> DWORD
			{
				unload();
				return 0;
			}, nullptr, 0, nullptr);
		return 0;
	}
	else if (msg == WM_KEYDOWN && wparam == 'C') {

	}
	if (showMenu) {
		// 菜单打开：ImGui 先处理
		if (ImGui_ImplWin32_WndProcHandler(wnd, msg, wparam, lparam))
			return 0;
		if (msg >= WM_MOUSEFIRST && msg <= WM_MOUSELAST) {
			// 特别处理：WM_MOUSEMOVE 可能携带点击信息，也需要拦截
			return 0;
		}
		if (msg == WM_INPUT) {
			return 0;   // 不传给 CallWindowProc
		}
	}

	return ::CallWindowProcW(game->pOldWndProc, wnd, msg, wparam, lparam);

}