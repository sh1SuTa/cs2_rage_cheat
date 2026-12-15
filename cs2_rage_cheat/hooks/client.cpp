#include "client.h"
#include"../feature/movement.h"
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
		context::LocalPlayerPawn = *((DWORD64*)(client_base + cs2_dumper::offsets::client_dll::dwLocalPlayerPawn));
		if (!context::LocalPlayerPawn) {
			OutputDebugStringA("[CS2] LocalPlayerPawn FALSE! \n");
			return ((FrameStageNotifyFn)orgin_frame_stage_notify)(thisptr, stage);
		}
		RageBot::local.local_team = *((uint8_t*)(context::LocalPlayerPawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iTeamNum));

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
static StagedCmd staged;
void CommitToGame(void* base)
{
	

	auto* pBaseCmd = *reinterpret_cast<uint8_t**>(
		reinterpret_cast<uint8_t*>(base) + 0x40);    // 0x1C9158 rdx=[rbx+0x40]
	if (!pBaseCmd) return;                           // 0x1C9188 test rdx,rdx / je

	auto* angleObj = *reinterpret_cast<uint8_t**>(pBaseCmd + 0x40);  // 0x1C918D

	// 范围卫式（0x1C9191–0x1C919B）：angleObj 无效只跳过角度，仍写移动量
	bool angleOk = reinterpret_cast<uintptr_t>(angleObj) - 0x10000 <= 0x7FFFFFFEFFFELL;

	if (angleOk) {
		*reinterpret_cast<float*>(angleObj + 0x18) = staged.pitch;  // 0x1C91A5
		*reinterpret_cast<float*>(angleObj + 0x1C) = staged.yaw;    // 0x1C91B6
		*reinterpret_cast<float*>(angleObj + 0x20) = staged.roll;   // 0x1C91C7
	}
	*reinterpret_cast<float*>(pBaseCmd + 0x58) = staged.fwd;        // 0x1C91D4
	*reinterpret_cast<float*>(pBaseCmd + 0x5C) = staged.left;       // 0x1C91E1
	*reinterpret_cast<float*>(pBaseCmd + 0x60) = staged.up;         // 0x1C91EE
	*reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(base) + 0x60) = staged.flags; // 0x1C91FA
}
void BuildCommand(void* cmd, void** second_slot) {
	if (!cmd)                       return;
	if (!*second_slot)              return;
	//本 tick 的命令标志快照，后面会被修改，并在函数尾部写回`cmd+0x70`
	uint64_t saved = *(uint64_t*)((uint8_t*)cmd + 0x70);
}
void* GetCurrentCmd(void* input) {
	//void* ctx  = ((context::GetCtx_t)(context::client_module + 0x96C010))(0);//48 83 EC 28 83 F9 FF 75  17 48 8B 0D ?? ?? BF 01 48 8D 54 24 ??
	void* mgr = ((GetMgr_t)(context::client_module + CUserCmd::kGetUserCmdManager_rva))(reinterpret_cast<void*>(input));//41 56 41 57 48 83 EC 48  48 8D 54 24 68 E8 ?? ??
	int   seq = *(int*)((char*)mgr + 0x5910);//0x5910 = m_nLastOutgoingCommand
	void* cmd = ((GetCmd_t)(context::client_module + CUserCmd::kGetCUserCmdBySequenceNumber_rva))(input, seq);
	return cmd;
}
// PreTick: 0x2A0F90–0x2A21DB（.pdata 拆成 10 块）
// 原型（事实）：void F2A0F90(int slot)，只用 ECX；返回值未被使用
#ifdef TEST


void PreTick(int slot)
{
	if (slot != 0) return;                    // 0x2A0F92

	// ---- A. 静态初始化 ----
	F29A670();                                 // 0x2A0FDB
	F29A770();                                 // 0x2A0FE0  按名字查表填偏移全局

	// ---- B. 时间步长 dt ----
	const double now = F2A0CF0();              // 0x2A0FE5  时钟
	double delta = now - g_lastTime;           // 0x9F3CA0
	if (delta < 0.0) delta = 0.0;              // clamp(0, 1)
	if (delta > 1.0) delta = 1.0;
	g_lastTime = now;                         // 0x2A1016
	g_dt = (float)delta;                // 0x9F3CA8

	// ---- C. 清零默认状态区 ----
	ZeroMemory(reinterpret_cast<void*>(0x9F3BE0), 0x80);  // 0x2A10B1
	// 另清 0x9F3BA4/BB4/D98/ED8/EE0/F58

	// ---- D. 惰性初始化（与钩子入口同构）----
	if (!g_inited) {                           // 0xCD1304
		F3A0B60(&g_ctrl);                      // 0x2A1159 → 0x1108A00
		g_pawn = F3A0C50(&g_ctrl);              // 0x2A116F → 0x11089F8
		g_inited = true;
	}

	void* pawn = g_pawn;
	if (!pawn) {
		SetStatus("no local pawn");             // 0x2A21A9
		goto TAIL;
	}

	// ---- E. pawn 合法性 ----
	const int pawnIdx = F11200(
		reinterpret_cast<uint8_t*>(pawn) + *(uint32_t*)0xCA09F0);  // 0x2A11D6

	if ((uint32_t)(pawnIdx - 1) > 999 ||
		!*(uint8_t*)0xCFE7B0 ||
		!*(uint8_t*)0xCD1AC4 ||
		!*(uint64_t*)0x961A38) {
		SetStatus("invalid state");             // 0x2A216E
		goto TAIL;
	}

	// ---- F. pawn 变化 → 重置 ----
	if (g_cachedPawn != pawn) {                // 0x9F3CB0
		F2A8B60();                              // 0x2A121D  清容器链表
		ZeroMemory(reinterpret_cast<void*>(0x9F3DD4), 0xB4);
		F29D2A0();                              // 0x2A133C
	}
	g_cachedPawn = pawn;                        // 0x2A1349

	// ---- G. 武器 vdata ----
	void* vd = F_F3A0(
		reinterpret_cast<uint8_t*>(pawn) + *(uint32_t*)0xCA0A0C);   // 0x2A1379
	if (!vd) { SetStatus("no weapon"); goto TAIL; }

	void* vdata = reinterpret_cast<uint8_t*>(F_F3A0(
		F3A0940(&tmp, F11200(
			reinterpret_cast<uint8_t*>(vd) + *(uint32_t*)0xCA0A10)))
		+ *(uint32_t*)0x9619C0 + *(uint32_t*)0x9619A0);             // 0x2A13BA
	if (!vdata) { SetStatus("no weapon vdata"); goto OUT; }          // 0x2A13C7

	// ---- H. 取输入视角 ----
	void* input = *(void**)0x961A38;
	const int off = F29B030(input);            // 0x2A14FD  视角字段偏移
	if (!off) { SetStatus("input view angles invalid"); goto OUT; }

	auto* va = reinterpret_cast<float*>(static_cast<uint8_t*>(input) + off);
	float pitch = F_F3D0(va);                   // 0x2A1566
	float yaw = F_F3D0(va + 1);               // 0x2A1572

	// ---- I. ConVar 与归一化 ----
	const float sens = GetConVar("sensitivity", 1.0f);   // 0x6DE7C8
	const float myaw = GetConVar("m_yaw", 0.022f); // 0x74110C
	const float mpit = GetConVar("m_pitch", 0.8f);   // 0x741148

	pitch = Wrap360(pitch);                     // floorf(x/360+0.5)
	yaw = Wrap360(yaw);

	// ---- J. 派生量与分组配置 ----
	F2AE840(&s);  F2AD890(&s);  F2AE9B0(&s);    // 0x2A17A6 / 0x2A1804 / 0x2A186E
	const int idx = FEF270(0x94F764, F2A0E40(&a, &b) ? b : 0);  // 0x2A19B6

	// ---- K. 打包快照 → 子模块 ----
	F2A8510(&snapshot, (float)now);             // 0x2A1DFB
	F2AAFE0(&cmdLocal);                          // 0x2A1E05
	if (vdata) F29D320(&cmdLocal);
	else       *(uint8_t*)0x9F3E98 = 0;
	F29EA40(&cmdLocal);                          // 0x2A1E27
	F29EE30(&cmdLocal);                          // 0x2A1E31

	// ---- L. 平滑并写回输入视角（唯一写游戏内存处）----
	if (g_targetPitch != g_curPitch || g_targetYaw != g_curYaw) {  // 0x2A1E5B
		const float step = g_dt * 64.0f * 8.0f;
		SmoothAndClamp(&pitch, &yaw, step);      // pitch 夹 ±89
		if (std::isfinite(pitch) && std::isfinite(yaw)) {
			F13280(va, &pitch);              // 0x2A207E
			F13280(va + 1, &yaw);                // 0x2A208C
		}
		*(float*)0x9F3C40 = pitch;
		*(float*)0x9F3C44 = yaw;
		*(uint8_t*)0x9F3C3C = 1;
		*(uint32_t*)0x9F3C48 = 0;
	}

	F29F130(&cmdLocal);                          // 0x2A20ED

	if (dil && *(uint8_t*)0x957168 && *(uint8_t*)0x9571B4)
		F2A0090(&cmdLocal);                      // 0x2A2158

TAIL:
	if (*(uint64_t*)0x9F3CB0) {
		F2A8B60();
		F29D2A0();
	}
	*(uint64_t*)0x9F3CB0 = 0;                    // 0x2A21CB
OUT:
	return;                                       // 0x2A143E
}

#endif // TEST


vector SnapshotAngles(void* cmd)
{
	auto* p1 = *reinterpret_cast<uint8_t**>(
		static_cast<uint8_t*>(cmd) + 0x40);          // CBaseUserCmdPB
	if (!MEM::Valid(p1)) return;

	auto* p2 = *reinterpret_cast<uint8_t**>(p1 + 0x40);
	if (!MEM::Valid(p2)) return;
	vector angles;
	angles.x = *reinterpret_cast<float*>(p2 + 0x18);   // Pitch
	angles.y = *reinterpret_cast<float*>(p2 + 0x1C);   // Yaw
	angles.z = *reinterpret_cast<float*>(p2 + 0x20);   // Roll

	return angles;
}
Entity_t getEntityByController(cs2_player_controller* controller)
{
	Entity_t entity;

	return entity;
}
Entity_t RefreshLocal() {
	const uintptr_t client_base = reinterpret_cast<uintptr_t>(game->client_module);

	auto* local_controller = *reinterpret_cast<void**>(
		client_base + cs2_dumper::offsets::client_dll::dwLocalPlayerController);
	Entity_t entity;
	entity.pawn = *((DWORD64*)(client_base + cs2_dumper::offsets::client_dll::dwLocalPlayerPawn));
	entity.GameSceneNode = *((DWORD64*)(entity.pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_pGameSceneNode));
	entity.eye = *reinterpret_cast<vector*>(entity.pawn + cs2_dumper::schemas::client_dll::C_BasePlayerPawn::m_vecLastCameraSetupLocalOrigin);
	entity.pos = *reinterpret_cast<vector*>(entity.GameSceneNode + cs2_dumper::schemas::client_dll::CGameSceneNode::m_vecOrigin);
	entity.viewOffset = *reinterpret_cast<vector*>(entity.pawn + cs2_dumper::schemas::client_dll::C_BaseModelEntity::m_vecViewOffset);
	entity.angle = *reinterpret_cast<vector*>(entity.pawn + cs2_dumper::schemas::client_dll::C_CSPlayerPawn::m_angEyeAngles);
	entity.team = *reinterpret_cast<uint8_t*>(entity.pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iTeamNum);
	entity.health = *reinterpret_cast<int*>(entity.pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iHealth);
	entity.armor = *reinterpret_cast<int*>(entity.pawn + cs2_dumper::schemas::client_dll::C_CSPlayerPawn::m_ArmorValue);
	//entity.bone_list 这是自己，不用骨骼
	return entity;

}
bool __fastcall myCreateMove(sdk::ccsgo_input* thisptr, unsigned int stage, bool active)//input, stage就是slot槽
{
	
		

		
		bool result = reinterpret_cast<fnCreateMove>(orgin_createMove)(thisptr, stage, active);

		if (!Menu::RageBot ) {
			return result;
		}
		auto cmd=GetCurrentCmd(thisptr);
		if (!cmd) {
			return result;
		}
		
		Entity_t localEntity = RefreshLocal();
		getEntityByController((cs2_player_controller*)local_controller);

		//从 cmd 读取角度，再存入
		localEntity.angle = SnapshotAngles(cmd);
		
		
			

		const auto viewAngles = *(QAngle*)((uint8_t*)thisptr + CCSGOInput::m_angViewAngles);
	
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
