#pragma once
#include<Windows.h>
#include <mutex>
//只实现hook函数的替代品
#include"../output/offsets.hpp"
#include"../output/client_dll.hpp"
#include"../game/Game.h"
#include"../sdk/cvar.h"
#include"../menu/Menu.h"
#include"../context/entity.h"
#include"../sdk/engine.h"
#include"../sdk/inputsystem.h"
#include"../game/RageBot.h"
#include"../include/engine/cusercmd.h"
namespace client {//只放自己用的，不放公用
	inline uintptr_t entity_list;
	
	
	
};

struct cs2_player_controller {
	bool get_pawn_is_alive();
};
struct cview_setup
{
	char pad_0[0x490];
	float ortho_left; // 0x0494
	float ortho_top; // 0x0498
	float ortho_right; // 0x049C
	float ortho_bottom; // 0x04A0
	char pad_1[0x38];
	float fov; // 0x04D8
	float fov_viewmodel; // 0x04DC
	vector origin; // 0x04E0
	char pad_2[0xC];
	vector view; // 0x04F8
	char pad_3[0x14];
	float aspect_ratio; // 0x0518
};
struct global_vars_t
{
	float real_time; //0x0000
	int32_t frame_count; //0x0004
	float frame_time; //0x0008
	float abs_frame_time; //0x000C
	int32_t max_clients; //0x0010
	char pad0[0xC];
	// Everything under this commend is suppose to be in it's own class inside globalvariables,
	// but I'm too lazy to do that, so I'm just going to leave it here.
	char pad1[0x8];
	float interval_per_tick; // 0x0008
	float cur_time; //0x000C
	float flCurrentTime2; //0x0010
	char pad2[0x148];
	char* map_path; //0x0164
	char* map_name; //0x016C
}; // Size: 0x0200
// 暂存区：NL 用静态记录 0xCF9FA0，你用局部结构即可
struct StagedCmd {
	float pitch, yaw, roll;     // +0x00/+0x04/+0x08
	float fwd, left, up;        // +0x0C/+0x10/+0x14
	// ...
	void* flags;                // +0x28
};
void my_override_view(void* rcx, cview_setup* view_setup);
using fnOverrideView= void(__stdcall*)( void*, cview_setup*);
inline void* orgin_override_view = nullptr;

LONG64 frame_stage_notify(void* thisptr, int stage);
using FrameStageNotifyFn = __int64(__fastcall*)(void* thisptr, int stage);
inline void* orgin_frame_stage_notify = nullptr;

bool myCreateMove(sdk::ccsgo_input* thisptr, unsigned int stage, bool active);
using fnCreateMove = bool(__fastcall*)(void* thisptr, unsigned int stage, bool active);
inline void* orgin_createMove = nullptr;

__int64 __fastcall myProcessBullet(void* trace_obj, __int64 start,
	__int64* dir, void* filter,
	int max_pen, char mode);
using fnProcessBullet = __int64(__fastcall*)(
	void* trace_obj,     // a1
	__int64 start,       // a2
	__int64* dir,        // a3
	void* filter,        // a4 ← 这就是 filter
	int max_pen,         // a5
	char mode            // a6
	);
inline void* ProcessBullet_original = nullptr;

void* myFillCmdAngles(void* a0, void* a1, void* a2, void* a3, void* a4, void* a5, void* a6, void* a7);
using fnFill_cmd_angles = void*(__fastcall*)(void* a0, void* a1, void* a2, void* a3, void* a4, void* a5, void* a6, void* a7);
inline void* orgin_fill_cmd_angles = nullptr;

inline global_vars_t* GlobalVars;
inline cs2_player_controller* LocalPlayerController;


using GetMgr_t = void* (__fastcall*)(void* ctx);
using GetCmd_t = void* (__fastcall*)(void* ctx, int seq);