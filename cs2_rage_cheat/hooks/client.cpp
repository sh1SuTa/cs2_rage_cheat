#include "client.h"

void my_override_view(void* rcx, cview_setup* view_setup)
{
	const auto client_base = reinterpret_cast<uintptr_t>(game->client_module);
	
	static float progress = 0.f;
	static bool was_on = false;

	const bool cfg_now = Menu::third_person;//开关
	static bool cfg_prev = false;
	const bool cfg_rising = cfg_now && !cfg_prev;
	cfg_prev = cfg_now;

	bool run_thirdperson = false;
	const void* dbg_ctrl = nullptr;
	bool dbg_alive = false;

	if (cfg_now)
	{
		// GlobalVars/LocalPlayerController 每帧重读（切图/大厅重写槽位，缓存指针悬垂）
		if (game->client_module) {
			uintptr_t ptr = (reinterpret_cast<uintptr_t>(game->client_module) + cs2_dumper::offsets::client_dll::dwGlobalVars);
			uintptr_t	GlobalVarsptr =*(uintptr_t*)ptr;
			GlobalVars = reinterpret_cast<global_vars_t*>(GlobalVarsptr);
		}
			
		__try
		{
			if (game->client_module) {
				uintptr_t long_client_module = (uintptr_t)game->client_module;
				LocalPlayerController = *reinterpret_cast<cs2_player_controller* const*>(
					long_client_module + cs2_dumper::offsets::client_dll::dwLocalPlayerController);
			}
				

			if (LocalPlayerController)
			{
				dbg_ctrl = LocalPlayerController;
				dbg_alive = LocalPlayerController->get_pawn_is_alive();
				run_thirdperson = dbg_alive || true;//true后面改为死亡时是否开启
			}
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {}
	}
	const auto bezier = [](const float t) { return t * t * (3.0f - 2.0f * t); };
	if (run_thirdperson)
	{
		// [14190] 进第三人称：直接调 thirdperson ConCommand 回调（原生全流程：视角快照+
		// 状态位+vcall+0x9D8(1)）。必须【每帧重放】不能只在勾选沿调一次——实测 9D8 置位
		// 只活一帧就被游戏相机/输入主循环复位（症状：视角闪一下回第一人称）；回调自带
		// 幂等门（vcall+310 查到已 TP 则 no-op），被复位帧会自动重新夺位，重生后也能自愈
		if (client_base)
		{
			__try
			{
				reinterpret_cast<void(__fastcall*)()>(client_base + cmd_thirdperson)();
			}
			__except (EXCEPTION_EXECUTE_HANDLER) {}
		}

		// var() 无 static：cvar 系统重建（切图/大厅）会释放 convar 对象，static 缓存悬垂
		// 是大厅注入闪退根因（见 project 记忆）；find 本身 SEH 防护，调用方判空
		var(cam_idealdist);
		var(cam_collision);
		var(cam_snapto);
		var(c_thirdpersonshoulder);
		var(c_thirdpersonshoulderaimdist);
		var(c_thirdpersonshoulderdist);
		var(c_thirdpersonshoulderheight);
		var(c_thirdpersonshoulderoffset);
		const float dist = Menu::third_distance;//菜单，第三人称距离
		progress = 1.f;
		if (cam_idealdist) cam_idealdist->value.fl = dist ;
		if (cam_collision) cam_collision->value.i1 = true;
		if (cam_snapto) cam_snapto->value.i1 = true;
		if (c_thirdpersonshoulder) c_thirdpersonshoulder->value.i1 = true;
		// 肩部偏移全清零 = 纯背后居中视角
		if (c_thirdpersonshoulderaimdist) c_thirdpersonshoulderaimdist->value.fl = 0.f;
		if (c_thirdpersonshoulderdist) c_thirdpersonshoulderdist->value.fl = 0.f;
		if (c_thirdpersonshoulderheight) c_thirdpersonshoulderheight->value.fl = 0.f;
		if (c_thirdpersonshoulderoffset) c_thirdpersonshoulderoffset->value.fl = 0.f;

		unsigned long long obj = 0;
		
		__try
		{
			obj = *reinterpret_cast<unsigned long long*>(client_base + tp_state_singleton);
			if (obj > 0x10000 && obj < 0x7FFFFFFFFFFFull)
				*reinterpret_cast<float*>(obj + 0x238) = dist ;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {}
		was_on = true;
		if (cfg_rising)
		{
			char szBuffer[224];
			sprintf_s(szBuffer, sizeof(szBuffer),
				"[tp] on: ctrl=%p alive=%d ideal=%p fl=%.1f shoulder=%p i1=%d dist=%.1f gv=%p\n",
				dbg_ctrl, dbg_alive ? 1 : 0,
				static_cast<const void*>(cam_idealdist), cam_idealdist ? cam_idealdist->value.fl : -1.f,
				static_cast<const void*>(c_thirdpersonshoulder), c_thirdpersonshoulder ? static_cast<int>(c_thirdpersonshoulder->value.i1) : -1,
				dist, static_cast<void*>(GlobalVars));
			OutputDebugStringA(szBuffer);
		}
		
	}
	
	else if (was_on)
	{
		// 关闭瞬间恢复第一人称：调 firstperson ConCommand 回调（原生复位：状态标志+
		// vcall+0x9D8(0)+FOV 恢复）；convar 复位保留兜底。只走一次（was_on 门闩），
		// 大厅/主菜单从未开启时完全不碰
		if (const auto client_base = reinterpret_cast<uintptr_t>(MEM::GetModuleBaseHandle(CLIENT_DLL)))
		{
			__try
			{
				reinterpret_cast<void(__fastcall*)()>(client_base + cmd_firstperson)();
			}
			__except (EXCEPTION_EXECUTE_HANDLER) {}
		}

		var(c_thirdpersonshoulder);
		if (c_thirdpersonshoulder) c_thirdpersonshoulder->value.i1 = false;
		was_on = false;
	}
	((fnOverrideView)orgin_override_view)(rcx, view_setup);
}
bool safe_read_entity(uintptr_t pawn, EspEntry* out)
{
	DWORD64 m_pGameSceneNode;
	Bone_joint_t* joints;
	__try {
		

		out->health = *reinterpret_cast<int*>(pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iHealth);
		if (out->health == 0) {
				return false;
		}
		
		

		out->team = *reinterpret_cast<uint8_t*>(pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iTeamNum);
		
		
		__try {

			
			 m_pGameSceneNode = *reinterpret_cast<uintptr_t*>(pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_pGameSceneNode);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			OutputDebugStringA("[CS2]   m_pGameSceneNode FALSE! \n");
			return false;
		}
		__try {

			 joints = *reinterpret_cast<Bone_joint_t**>(m_pGameSceneNode + 0x1C0);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			OutputDebugStringA("[CS2] bone joints FALSE! \n");
			return false;
		}
		
		for (auto i = 0u; i < 30; ++i)
			out->bone_list[i] = joints[i].pos;
		__try {
			out->origin = *reinterpret_cast<vector*>(m_pGameSceneNode + cs2_dumper::schemas::client_dll::CGameSceneNode::m_vecOrigin);
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			OutputDebugStringA("[CS2] origin pos false! \n");
			return false;
		}
		

		return true;   // ← 这个 return 在 __try 块末尾，可以
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		OutputDebugStringA("[CS2] safe_read_entity  false! \n");
		return false;
	}
}

LONG64 frame_stage_notify(void* thisptr, int stage)
{
	
	
	if (stage == 6) {

		const uintptr_t client_base = reinterpret_cast<uintptr_t>(game->client_module);
		
		RageBot::local.valid = true;
		std::memcpy(RageBot::local.view_matrix,
			reinterpret_cast<const void*>(client_base + cs2_dumper::offsets::client_dll::dwViewMatrix),
			sizeof(RageBot::local.view_matrix));
		client::entity_list = *reinterpret_cast<uintptr_t*>(
			client_base + cs2_dumper::offsets::client_dll::dwEntityList);
		
		

			// 本地玩家队伍
		auto* local_controller = *reinterpret_cast<void**>(
				client_base + cs2_dumper::offsets::client_dll::dwLocalPlayerController);
		LocalPlayerPawn = *((DWORD64*)(client_base + cs2_dumper::offsets::client_dll::dwLocalPlayerPawn));
		if (!LocalPlayerPawn) {
			OutputDebugStringA("[CS2] LocalPlayerPawn FALSE! \n");
			return ((FrameStageNotifyFn)orgin_frame_stage_notify)(thisptr, stage);
		}
		RageBot::local.local_team = *((uint8_t*)(LocalPlayerPawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iTeamNum));

		for (int i = 1; i <= 64; ++i) {
			auto pawn = RageBot::get_pawn_by_index(i);
			if (!pawn) {
				
				continue;
			}
			
			EspEntry e;
			if (!safe_read_entity(pawn, &e)) {
				continue;
			}
			// 过滤自己和队友
			if (e.team == RageBot::local.local_team || e.team == 0) continue;
			RageBot::local.enemies.push_back(e);
				
		}
		
		std::lock_guard lock(g_esp_mutex);
		g_esp_frame = std::move(RageBot::local);

	
	}

	return ((FrameStageNotifyFn)orgin_frame_stage_notify)(thisptr, stage);
}
inline void clear_subticks(sdk::Cuser_cmd* cmd)
{
	if (!cmd) return;
	auto base = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(cmd) + 0x40);
	if (!base) return;

	int32_t& count = *reinterpret_cast<int32_t*>(base + 0x20);
	auto rep = *reinterpret_cast<uint8_t**>(base + 0x28);
	if (count > 0 && rep) {                       // rep: +0 = allocated, +8 = elements[]
		auto elems = reinterpret_cast<uint8_t**>(rep + 8);
		for (int i = 0; i < count; ++i)
			if (elems[i])
				*reinterpret_cast<uint32_t*>(elems[i] + 0x10) = 0;  // 清 has_bits
	}
	count = 0;
}
inline bool add_subtick(sdk::Cuser_cmd* cmd,
	float when,                 // 0.0 ~ 1.0，tick 内的时间点
	int64_t button,             // 0 表示纯 analog 步
	bool pressed,
	float analog_forward = 0.f,
	float analog_left = 0.f,
	float pitch_delta = 0.f,
	float yaw_delta = 0.f)
{
	if (!cmd) return false;

	auto base = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(cmd) + 0x40);
	if (!base) return false;

	uint8_t* field = base + 0x18;                    // RepeatedPtrField<CSubtickMoveStep>
	int32_t& size = *reinterpret_cast<int32_t*>(field + 0x08);
	uint8_t* rep = *reinterpret_cast<uint8_t**>(field + 0x10);

	uint8_t* elem;
	if (rep && size < *reinterpret_cast<int32_t*>(rep)) {
		// 复用一个已构造好的元素（容量够时引擎也走这条路）
		elem = *reinterpret_cast<uint8_t**>(rep + 8 + size * 8);
		++size;
	}
	else {
		elem = reinterpret_cast<uint8_t*>(
			RageBot::g_allocStep(*reinterpret_cast<void**>(field)));   // 0x4F83C0(arena)
		if (!elem) return false;
		RageBot::g_addAllocated(field, elem);                          // 0x12370E0
	}

	// 复用旧元素时要先清残留 has_bits，否则旧 bit 会被一起带出去
	*reinterpret_cast<int64_t*>(elem + 0x18) = button;
	*reinterpret_cast<uint8_t*>(elem + 0x20) = pressed ? 1 : 0;
	*reinterpret_cast<float*>(elem + 0x24) = when;

	uint32_t bits = 0x01 | 0x02 | 0x04;                   // button + pressed + when
	if (button == 0 && analog_forward != 0.f) { *(float*)(elem + 0x28) = analog_forward; bits |= 0x08; }
	if (button == 0 && analog_left != 0.f) { *(float*)(elem + 0x2C) = analog_left;    bits |= 0x10; }
	if (pitch_delta != 0.f) { *(float*)(elem + 0x30) = pitch_delta; bits |= 0x20; }
	if (yaw_delta != 0.f) { *(float*)(elem + 0x34) = yaw_delta;   bits |= 0x40; }
	*reinterpret_cast<uint32_t*>(elem + 0x10) = bits;

	return true;
}
void clear_subticks(uint8_t* pBaseCmd)
{
	if (!pBaseCmd) return;
	{
		char b[160];
		_snprintf_s(b, _TRUNCATE,
			"[BEFORE ] pBaseCmd + 0x20 =%d \n",
			*reinterpret_cast<int*>(pBaseCmd + 0x20));
		OutputDebugStringA(b);
	}
	*reinterpret_cast<int*>(pBaseCmd + 0x20) = 0;//+0x20  m_Size(= current_size)
	{
		char b[160];
		_snprintf_s(b, _TRUNCATE,
			"[AFTER ] pBaseCmd + 0x20 =%d \n",
			*reinterpret_cast<int*>(pBaseCmd + 0x20));
		OutputDebugStringA(b);
	}
}
bool __fastcall myCreateMove(sdk::ccsgo_input* thisptr, unsigned int stage, bool active)
{
	bool result = reinterpret_cast<fnCreateMove>(orgin_createMove)(thisptr, stage, active);
	if (!thisptr || !Menu::RageBot ) return result;
	
	__try
	{
		
		//void* ctx  = ((context::GetCtx_t)(context::client_module + 0x96C010))(0);//48 83 EC 28 83 F9 FF 75  17 48 8B 0D ?? ?? BF 01 48 8D 54 24 ??
		void* mgr = ((GetMgr_t)(context::client_module + CUserCmd::kGetUserCmdManager_rva))(reinterpret_cast<void*>(context::localController));//41 56 41 57 48 83 EC 48  48 8D 54 24 68 E8 ?? ??
		int   seq = *(int*)((char*)mgr + 0x5910) ;//0x5910 = m_nLastOutgoingCommand
		//sdk::Cuser_cmd* cmd = ((GetCmd_t)(context::client_module + CUserCmd::kGetCUserCmdBySequenceNumber_rva))(reinterpret_cast<void*>(context::localController), seq);
		const auto cmd = reinterpret_cast<uint8_t*>(mgr) + 0x98 * (static_cast<unsigned>(seq) % 150);
		//if (*reinterpret_cast<const int*>(cmd + 0x8) != seq) {
		//	//+8 存储的是序号
		//	return result;
		//}
		if (!cmd) return result;
		auto pBaseCmd = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(cmd) + 0x40);
		auto services = *reinterpret_cast<std::uintptr_t*>(context::localPawn +
			cs2_dumper::schemas::client_dll::C_BasePlayerPawn::m_pMovementServices);
		
		
		RageBot::CmdPlan plan;
		static bool stopFire = false;
		auto* const held = reinterpret_cast<unsigned long long*>(cmd + 0x60);
		auto* const changed = reinterpret_cast<unsigned long long*>(cmd + 0x68);
		if (RageBot::think(thisptr, seq, plan) && plan.shoot) {  // 选不到目标/伤害不够 → 不动作
			
			
			if (plan.want_stop) {
				__try
				{
					
				}
				__except (EXCEPTION_EXECUTE_HANDLER) {
					OutputDebugStringA("[CS2] apply_stop EXCEPTION!");
				}
			}if (plan.shoot) {
				__try
				{
					
					*held |= 1ull;
					*changed |= 1ull;
					stopFire = true;
				}
				__except (EXCEPTION_EXECUTE_HANDLER) {
					OutputDebugStringA("[CS2] apply_shoot EXCEPTION!");
				}
			}
			 
		
			
		}if (stopFire) {
			__try
			{

				*held &= ~1ull;
				*changed |= 1ull;
				stopFire = false;
			}
			__except (EXCEPTION_EXECUTE_HANDLER) {
				OutputDebugStringA("[CS2] apply_stopFire EXCEPTION!");
			}
		}
			

		const auto viewAngles = *(QAngle*)((uint8_t*)thisptr + CCSGOInput::m_angViewAngles);
		
		
		

		bool  shoot = false;
		float fire_when = 0.f;
		convar* subtickMovement = sdk::Cvar->find("sv_subtick_movement_view_angles");//判断是否开启了子帧移动，功能在后续会加入
		bool on = subtickMovement && subtickMovement->value.i1;
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
			OutputDebugStringA("[CS2] myCreateMove EXCEPTION!");
			return result;
	}
	return result;
}

void* myFillCmdAngles(void* a0, void* a1, void* a2, void* a3, void* a4, void* a5, void* a6, void* a7)
{
	void* result = reinterpret_cast<fnFill_cmd_angles>(orgin_fill_cmd_angles)(a0, a1, a2, a3, a4, a5, a6, a7);
	if (a1)
	{
		__try {
			const auto cmd = *reinterpret_cast<unsigned char**>(static_cast<unsigned char*>(a1) + 0x18);
			if (cmd)
			{
				if (Menu::silentEnable&& Menu::RageBot)
				{
					*reinterpret_cast<float*>(cmd + 0x18) = RageBot::ClosestHeadPos.aimPitch;
					*reinterpret_cast<float*>(cmd + 0x1C) = RageBot::ClosestHeadPos.aimYaw;
					
				}
			}
			
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {}
	}
	return result;
}




bool cs2_player_controller::get_pawn_is_alive()
{
	uintptr_t ptr = uintptr_t(this) + cs2_dumper::schemas::client_dll::CCSPlayerController::m_bPawnIsAlive;
	return *(bool*)ptr;
}
