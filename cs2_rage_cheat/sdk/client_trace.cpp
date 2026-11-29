#pragma once
#include"client_trace.h"

bool CalculateWallbangDamage(const vector& eye_pos,
	const vector& target_head, DWORD64 clientAddress, float& outDamage) {
	if (!TraceBullet_fn || !TraceBulletCtor || !TraceFilterInit)
		return false;
	// 1. 构造 filter
	TraceFilter filter = make_bullet_filter(*reinterpret_cast<void**>(clientAddress + cs2_dumper::offsets::client_dll::dwLocalPlayerPawn));

	// 2. 方向
	vector dir = (target_head - eye_pos);
	// 3. 构造 TraceBullet 对象
	static thread_local TraceBulletObj obj;
	TraceBulletCtor(&obj);
	TraceBulletReset_target(&obj); //每次做一次新的 wallbang 计算前
	vector start = eye_pos;
	vector dir_copy = dir;
	vector out_hit{};
	__try {
		traceBullet_dataInit(&obj, &start, &dir, &filter, 4, 0);//完成了 trace 和建层
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		OutputDebugStringA("[wallbang] traceBullet_dataInit crashed\n");
		return false;
	}
	weapon::WeaponData weaponData;
	__try {
		weaponData = weapon::getCurrentWeaponData();
		 
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		OutputDebugStringA("[wallbang] getCurrentWeaponDamage   crashed\n");
	}
	__try {

		
		
		TraceBulletDamage(&obj, (float)weaponData.damage, weaponData.penetration, weaponData.rangeModifier, 4, 0xFF, nullptr);
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		OutputDebugStringA("[wallbang]   TraceBulletDamage crashed\n");
		return false;
	}

	if (obj.layer_count <= 0 || obj.layer_count > 8 || !obj.second_vector) {
		OutputDebugStringA("[CS2] obj.layer_count False !");
		return false;
	}
	auto* raw = reinterpret_cast<uint8_t*>(obj.second_vector);
	

	const Lay* last = reinterpret_cast<const Lay*>(raw + (obj.layer_count - 1) * 0x18);
	const Lay* playerLay = reinterpret_cast<const Lay*>(raw + (obj.layer_count - 2) * 0x18);
	uint8_t* base = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(&obj) + 0x08);
	if (!base) base = reinterpret_cast<uint8_t*>(&obj) + 0x18;
	auto surfOf = [&](const Lay* e) -> uint8_t* { return base + (e->surfIdx & 0x7FFF) * 0x38; };

	
	if (last->pen == 1.0f && last->dmg == 0.0f) {// 被墙挡住last->pensLeft依然不一定为0
		outDamage = 0.0;
		return false;
	}
	
	
	

	// 最后一层属于玩家（射线终止在 hitbox 里）→ 命中
	bool endedInPlayer = (*(surfOf(last) + 0x33) == 1);
	if (!endedInPlayer ) {
		outDamage = 0.0;
		return false;
	}
	outDamage = playerLay->dmg;
	
	

	
	
	return true;
}