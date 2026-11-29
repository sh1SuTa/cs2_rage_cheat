#include "hook_manager.h"

void HookManager::detach()
{
	MH_DisableHook(MH_ALL_HOOKS);

	std::this_thread::sleep_for(std::chrono::milliseconds(300));
	if (game->hWindow && game->pOldWndProc)
		SetWindowLongPtrW(game->hWindow, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(game->pOldWndProc));
	MH_Uninitialize();
	FreeLibraryAndExitThread(reinterpret_cast<HMODULE>(game->base), 0);
}
template <typename Fn>
bool create_and_enable_hook(LPVOID target, Fn detour, void** original, const char* name)
{
    // 1. 创建
    MH_STATUS status = MH_CreateHook(
        target,
        reinterpret_cast<LPVOID>(detour),
        original);

    if (status != MH_OK && status != MH_ERROR_ALREADY_CREATED)
    {
        char buf[256];
        sprintf_s(buf, "[CS2] %s CreateHook failed: %d\n", name, status);
        OutputDebugStringA(buf);
        return false;
    }

    // 2. 启用
    status = MH_EnableHook(target);
    if (status != MH_OK )
    {
        char buf[256];
        sprintf_s(buf, "[CS2] %s EnableHook failed: %d\n", name, status);
        OutputDebugStringA(buf);
        return false;
    }

    return true;
}
void HookManager::init(Game game)
{
	if (MH_Initialize() != MH_OK) {
		OutputDebugStringA("[CS2] MH_Initialize失败！\n");
		return;
	}
    create_and_enable_hook(game.OverrideView, my_override_view, &orgin_override_view, "OverrideView");
    create_and_enable_hook(game.present_target, present, &orgin_present, "present");
    create_and_enable_hook(game.FrameStageNotify, frame_stage_notify, &orgin_frame_stage_notify, "FrameStageNotify");
    create_and_enable_hook(game.create_move, myCreateMove, &orgin_createMove, "CreateMove");
    create_and_enable_hook(game.fillCmdAngles, myFillCmdAngles, &orgin_fill_cmd_angles, "fillCmdAngles");

}
