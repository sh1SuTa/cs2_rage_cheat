#pragma once
#include"./context/entity.h"
#include"../sdk/inputsystem.h"
#include"../include/engine/ccsgoinput.h"
#include"../output/client_dll.hpp"
#include"../menu/Menu.h"
#include"../game/Game.h"
#include"../sdk/engine.h"
namespace RageBot {
	
	struct cs2_player_pawn;
	
	inline DWORD64 entity_list;
	inline DWORD64 get_pawn_by_index(int index);
	struct Aim_cand
	{
		vector headPos;
		float fov=200.f;
		float aimPitch, aimYaw;
		bool found;
	};
	struct CmdPlan {
		bool   shoot = false;
		bool   want_stop = false;
		float  fire_when = 0.90f;//[0, 1)
		float  stop_fwd = 0.f;           // 反向 
		float  stop_left = 0.f;
		QAngle aim{};
		int    target_hitbox = -1;
		const char* exit = "";            // 调试：命中的退出门名
	};

	inline Aim_cand ClosestHeadPos;
	inline EspFrame local;
	void run(sdk::ccsgo_input* csInput);
	bool damagePrediction(vector targetPos);
	bool think(sdk::ccsgo_input* input, int tick, CmdPlan& plan);
	bool autoStop(sdk::Cuser_cmd* cmd, vector vel /* m_vecAbsVelocity */, const QAngle& viewAng);
	using fn_alloc_step = void* (*)(void* arena);                 // client.dll + 0x4F83C0
	using fn_add_allocated = void* (*)(void* field, void* elem);     // client.dll + 0x12370E0

	inline fn_alloc_step    g_allocStep = reinterpret_cast<fn_alloc_step>(context::client_module + 0x4F83C0);
	inline fn_add_allocated g_addAllocated = reinterpret_cast<fn_add_allocated>(context::client_module + 0x12370E0);

	inline bool foundTarget;
	// ---------- 跨 tick 状态 ----------
	struct State {
		void* target = nullptr;    // 锁定的 pawn（每 tick 都要 target_valid 复查）
		int   hitbox = -1;
		int   acquire_tick = -1;         // 首次锁定该目标的 tick（反应时间起点）
		int   last_fire_tick = -1000;
		int   last_kill_tick = -1000;      // 由外部命中/击杀回调写
		int   last_shot_seed = -1;
		bool  waiting_release = false;    // 上一发后必须先松开攻击键（m_bWaitForNoAttack）
		int   reselect_count = 0;
		int   tick = 0;
	};
	inline State st;
	// ---------- solve()：你 run() 里"选点 + 伤害 + 命中率"的那一半 ----------
	struct Solve {
		bool   have_target = false;
		void* pawn = nullptr;
		int    hitbox = -1;
		int    damage = 0;           // 期望伤害
		float  hitchance = 0.f;         // 0~1
		QAngle aim{};                     // 解算出的瞄准角
		bool   resolver_ok = false;       // 解算是否收敛
		bool   seed_miss = false;       // 上一发 seed 判定为 miss（可选门）
	};
	Solve solve(sdk::ccsgo_input* in, int tick);
	bool compute_stop(float& fwd, float& lft, float yaw);
	bool apply_stop(uint8_t* pBaseCmd, const CmdPlan& p, uintptr_t services);
	void commit(const RageBot::CmdPlan& plan, int tick, int cmd_seq);
}