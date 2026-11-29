#include "RageBot.h"
constexpr float k_rad2deg = 180.f / 3.14159265f;
__declspec(noinline) bool aim_read_view(const void* input, float* p, float* y, float* r)
{
	__try
	{
		const auto va = reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(input)
			+ CCSGOInput::m_angViewAngles);
		*p = va[0];
		*y = va[1];
		*r = va[2];
		return true;
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return false;
	}
}
__declspec(noinline) bool read_local_eye_seh(vector* eye)
{
	__try
	{
		
		const auto pawn = *reinterpret_cast<DWORD64*>(reinterpret_cast<DWORD64>(game->client_module) + cs2_dumper::offsets::client_dll::dwLocalPlayerPawn);
		if (!pawn)
			return false;
		const auto node = *reinterpret_cast<DWORD64*>(pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_pGameSceneNode);
		if (!node)
			return false;
		*eye = *reinterpret_cast<vector*>(node + cs2_dumper::schemas::client_dll::CGameSceneNode::m_vecAbsOrigin);
		eye->z += *reinterpret_cast<float*>(pawn + cs2_dumper::schemas::client_dll::C_BaseModelEntity::m_vecViewOffset+8);
		return true;
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return false;
	}
}

void calc_angle(const vector& from, const vector& to, float* pitch, float* yaw)
{
	const auto dx = to.x - from.x;
	const auto dy = to.y - from.y;
	const auto dz = to.z - from.z;
	const auto hyp = std::sqrt(dx * dx + dy * dy);
	*yaw = std::atan2(dy, dx) * k_rad2deg;
	*pitch = std::atan2(-dz, hyp) * k_rad2deg;
}
float angle_diff(const float a, const float b)
{
	auto d = std::fmod(a - b, 360.f);
	if (d > 180.f)
		d -= 360.f;
	if (d < -180.f)
		d += 360.f;
	return d;
}
DWORD64 RageBot::get_pawn_by_index(int index) {
	__try {

		uintptr_t chunk = *reinterpret_cast<uintptr_t*>(
			RageBot::entity_list + 0x10);
		if (!chunk) return 0;
		auto* controller = *reinterpret_cast<void**>(
			chunk + 0x70 * index);
		if (!controller) return 0;
		uint32_t pawn_handle = *reinterpret_cast<uint32_t*>(
			reinterpret_cast<uintptr_t>(controller)
			+ cs2_dumper::schemas::client_dll::CBasePlayerController::m_hPawn);
		if (pawn_handle == 0 || pawn_handle == 0xFFFFFFFF)
			return 0;
		const int pawn_chunk_idx = (pawn_handle & 0x7FFF) >> 9;
		const int pawn_entry_idx = pawn_handle & 0x1FF;
		uintptr_t pawn_chunk = *reinterpret_cast<uintptr_t*>(
			RageBot::entity_list + 0x10 + 8 * pawn_chunk_idx);
		if (!pawn_chunk) return 0;
		auto pawn = *reinterpret_cast<DWORD64*>(
			pawn_chunk + 0x70 * pawn_entry_idx);
		if (!pawn) return 0;
		return pawn;

	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		return 0;
	}
}
__declspec(noinline) bool read_bones_seh(RageBot::cs2_player_pawn *pawn, vector out[])
{
	__try
	{
		const auto node = *reinterpret_cast<DWORD64*>(reinterpret_cast<DWORD64>(pawn) + cs2_dumper::schemas::client_dll::C_BaseEntity::m_pGameSceneNode);
		if (!node)
			return false;
		const auto joints = *reinterpret_cast<Bone_joint_t**>(node + 0x1C0);
		if (!joints)
			return false;
		for (auto i = 0u; i <= 22; ++i)
			out[i] = joints[i].pos;
		return true;
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return false;
	}
}
__declspec(noinline) bool aim_write_view(void* input, float p, float y)
{
	__try
	{
		const auto va = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(input)
			+ CCSGOInput::m_angViewAngles);
		va[0] = p;
		va[1] = y;
		va[2] = 0.f;
		return true;
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return false;
	}
}

bool safe_readEntity(uintptr_t pawn, BYTE& out)
{
	
	__try {
		out = *reinterpret_cast<uint8_t*>(pawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_iTeamNum);

		return true;   // ← 这个 return 在 __try 块末尾，可以
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		OutputDebugStringA("[CS2] safe_read_entity  false! \n");
		return false;
	}
}
void RageBot::run(sdk::ccsgo_input *csInput)
{
	float cur_p = 0.f, cur_y = 0.f, cur_r = 0.f;
	if (!aim_read_view(csInput, &cur_p, &cur_y, &cur_r))
		return;
	vector eye{};
	if (!read_local_eye_seh(&eye))
		return;
	
	
	auto n = 0;

	
	uintptr_t client_base = reinterpret_cast<uintptr_t>(game->client_module);
	RageBot::entity_list = *reinterpret_cast<uintptr_t*>(
		client_base + cs2_dumper::offsets::client_dll::dwEntityList);
	
	RageBot::ClosestHeadPos = Aim_cand{};
	for (auto i = 0; i < 64; i++) {
		auto pawn=RageBot::get_pawn_by_index(i);
		if (!pawn )
			continue;
		if (pawn == LocalPlayerPawn) continue;
		vector bones[23];
		if (!read_bones_seh(reinterpret_cast<RageBot::cs2_player_pawn*>(pawn), bones))
			continue;
		vector headPos = bones[7];
		float pitch = 0.f, yaw = 0.f;
		calc_angle(eye, headPos, &pitch, &yaw);
		const auto dp = angle_diff(pitch, cur_p);
		const auto dy = angle_diff(yaw, cur_y);
		const auto fov = std::sqrt(dp * dp + dy * dy);
		if (fov >= Menu::Fov)//剔除掉不在fov内的
			continue;
		BYTE team;
		if (!safe_readEntity(pawn, team)) {
			continue;
		}
		else if(team == RageBot::local.local_team)
		{
			continue;
		}
		
		
			
			
			if (!RageBot::damagePrediction(headPos))
			{
				continue;
			}
			else if (context::wallDamage>=Menu::damage)
			{
				RageBot::ClosestHeadPos.fov = fov;
				RageBot::ClosestHeadPos.headPos = headPos;
				context::targetHeadPos = headPos;
				RageBot::ClosestHeadPos.aimPitch = pitch;
				RageBot::ClosestHeadPos.aimYaw = yaw;
				RageBot::foundTarget = true;
				if (!Menu::silentEnable) {
					aim_write_view(csInput, pitch, yaw);
				}
				return;
			}
			else
			{
				continue;
			}
			
		
		
	}

}

bool RageBot::damagePrediction(vector targetPos)
{
	
	vector eye{};
	if (!read_local_eye_seh(&eye)) {
		OutputDebugStringA("[CS2] read_local_eye_seh FALSE!");

		return false;
	}
	context::targetHeadPos = targetPos;
	bool b=CalculateWallbangDamage(eye, targetPos, reinterpret_cast<DWORD64>(game->client_module), context::wallDamage);//墙伤害
	//后续添加防弹衣伤害

	
	return b;
}
inline bool fail(RageBot::CmdPlan& p, const char* why) { p.shoot = false; p.exit = why; return false; }
inline float local_speed()
{
	vector v{};
	if (!read_local_velocity(&v)) return 0.f;
	return sqrtf(v.x * v.x + v.y * v.y);   // 忽略 z：精度只看水平速度
}
bool RageBot::think(sdk::ccsgo_input* csInput, int tick, CmdPlan& plan)
{
	plan.exit = "ok";
	RageBot::st.tick = tick;
	// [0] 感知/求解（原来的 run() 前半段，不做任何 cmd 写入）
	Solve s = RageBot::solve(csInput, tick);
	/*
	// [1] not_ready —— 武器/节奏没就绪
	if (!weapon_ready(in, tick))
		return fail(plan, "not_ready");
	// [2] no_attack —— 上一发后必须先松开；或非自动开火模式下没按攻击键
	if (st.waiting_release) {
		if (attack_down(in)) return fail(plan, "no_attack");
		st.waiting_release = false;              // 已松开，允许下一发
	}
	if (!Menu::automatic_fire && !attack_down(in))
		return fail(plan, "no_attack");
		*/
	// [3] no_target —— 还没选出目标
	if (!s.have_target || !s.pawn) {
		if (st.target) { st.target = nullptr; st.acquire_tick = -1; }
		return fail(plan, "no_target");
	}
	// 目标切换：换目标就重置反应时间起点（NL 的 target_slot / reselect 行为）
	if (s.pawn != st.target || s.hitbox != st.hitbox) {
		st.target = s.pawn;
		st.hitbox = s.hitbox;
		st.acquire_tick = tick;
		++st.reselect_count;
	}
	
	// [11] target_slot —— 命中盒/槽位没解出来
	if (st.hitbox < 0 || s.hitbox < 0)
		return fail(plan, "target_slot");

	// ---------- 全部门通过：生成 cmd 计划 ----------
	plan.shoot = true;
	plan.aim = s.aim;
	plan.target_hitbox = s.hitbox;
	
	// quick stop pre-pass：先算停，再决定这一 tick 能不能真的开火
	float speed = local_speed();
	
	bool  need_stop = Menu::autoStop && (speed > 50.f);
	if (need_stop) {
		float cur_p = 0.f, cur_y = 0.f, cur_r = 0.f;
		if (!aim_read_view(csInput, &cur_p, &cur_y, &cur_r))
			return false;
		plan.want_stop = true;
		//后期做瞄准应该用 s.aim.yaw 传入 compute_stop
		RageBot::compute_stop( plan.stop_fwd, plan.stop_left, cur_y);
		// 还没停稳 → 整个 tick 用来减速，开火推到末段；已停稳 → 用正常 fire_when
		if (speed > 50.f) {
			plan.shoot = false;
			plan.exit = "quick_stop_prepass_exit";
			return false;
		}
	}
	
	return true;
}

inline void clear_subticks(sdk::Cuser_cmd* cmd)
{
	if (!cmd) return;

	// cmd->m_csgoUserCmd_base
	auto base = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(cmd) + 0x40);
	if (!base) return;                       // 空 cmd 时 base 可能为空

	*reinterpret_cast<int32_t*>(base + 0x20) = 0;   // subtick_moves.current_size = 0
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
// 纯计算，不碰 cmd
 bool RageBot::compute_stop(float& fwd, float& lft, float in_yaw)
{
	auto services = *reinterpret_cast<std::uintptr_t*>(
		context::localPawn +
		cs2_dumper::schemas::client_dll::C_BasePlayerPawn::m_pMovementServices);
	if (!services) return false;

	float kMaxSpeed = *reinterpret_cast<float*>(
		services + cs2_dumper::schemas::client_dll::CPlayer_MovementServices::m_flMaxspeed);
	if (kMaxSpeed < 1.f) return false;

	vector vel{};
	if (!read_local_velocity(&vel)) return false;

	float yaw = in_yaw * (3.14159265358979f / 180.f);
	float cy = cosf(yaw), sy = sinf(yaw);

	// 与你原来完全相同的表达式
	fwd = -(vel.x * cy + vel.y * sy) / kMaxSpeed;
	lft = (vel.x * sy - vel.y * cy) / kMaxSpeed;   // = wish.y / kMaxSpeed
	// 按长度收敛，而不是逐分量 clamp（逐分量 clamp 会改变方向）
	const float len = sqrtf(fwd * fwd + lft * lft);
	if (len > 1.f) {
		const float k = 1.f / len;
		fwd *= k;
		lft *= k;
	}
	return true;
}


 bool RageBot::apply_stop(uint8_t* pBaseCmd, const CmdPlan& p, uintptr_t services)
 {
	 if (!pBaseCmd) return false;

	 

	 *reinterpret_cast<float*>(pBaseCmd + 0x58) = p.stop_fwd;
	 *reinterpret_cast<float*>(pBaseCmd + 0x5C) = p.stop_left;
	 *reinterpret_cast<float*>(services + cs2_dumper::schemas::client_dll::CPlayer_MovementServices::m_flCmdForwardMove) = p.stop_fwd;
	 *reinterpret_cast<float*>(services + cs2_dumper::schemas::client_dll::CPlayer_MovementServices::m_flLeftMove) = p.stop_left;

	 
	 
	 return true;
 }


RageBot::Solve RageBot::solve(sdk::ccsgo_input* csInput, int tick)
{
	Solve s = Solve();
	float cur_p = 0.f, cur_y = 0.f, cur_r = 0.f;
	if (!aim_read_view(csInput, &cur_p, &cur_y, &cur_r))
		return s;
	RageBot::entity_list = *reinterpret_cast<uintptr_t*>(
		context::client_module + cs2_dumper::offsets::client_dll::dwEntityList);
	vector eye{};
	if (!read_local_eye_seh(&eye))
		return s;
	for (auto i = 0; i < 64; i++) {
		auto pawn = RageBot::get_pawn_by_index(i);
		if (!pawn)
			continue;
		if (pawn == LocalPlayerPawn) continue;
		vector bones[23];
		if (!read_bones_seh(reinterpret_cast<RageBot::cs2_player_pawn*>(pawn), bones))
			continue;
		vector headPos = bones[7];
		float pitch = 0.f, yaw = 0.f;
		calc_angle(eye, headPos, &pitch, &yaw);
		const auto dp = angle_diff(pitch, cur_p);
		const auto dy = angle_diff(yaw, cur_y);
		const auto fov = std::sqrt(dp * dp + dy * dy);
		if (fov >= Menu::Fov)//剔除掉不在fov内的
			continue;
		BYTE team;
		if (!safe_readEntity(pawn, team)) {
			continue;
		}
		else if (team == RageBot::local.local_team)
		{
			continue;
		}
		if (!RageBot::damagePrediction(headPos))
		{
			continue;
		}
		else if (context::wallDamage >= Menu::damage)
		{
			s.have_target = true;
			s.pawn = reinterpret_cast<void*>(pawn);
			s.hitbox = 7;
			s.damage = context::wallDamage;
			s.hitchance = 0.8;
			s.aim = { pitch ,yaw ,0.f };
			return s;
		}
		else
		{
			continue;
		}
	}
	return s;
}
// ---------- commit()：cmd 真正写成功后再动状态 ----------
 void RageBot::commit(const RageBot::CmdPlan& plan, int tick, int cmd_seq)
{
	if (!plan.shoot) return;
	RageBot::st.last_fire_tick = tick;
	RageBot::st.last_shot_seed = cmd_seq;      // 用 cmd 序号当 seed 绑定（NL 的 "seed fired | cmd %d"）
	RageBot::st.waiting_release = true;        // 下一发前要求松开攻击键
}
