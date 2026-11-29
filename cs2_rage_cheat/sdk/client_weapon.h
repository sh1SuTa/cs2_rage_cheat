#pragma once
#include<Windows.h>
#include"../output/client_dll.hpp"
#include"../output/offsets.hpp"
#include"../context/game.h"
namespace weapon {
	struct WeaponData {
		int damage;
		float penetration;//穿透/损失系数
		float rangeModifier;//距修

	};
	
	// handle -> 武器实体 -> CCSWeaponBaseVData* (+0x388) -> m_nDamage (+0x820)
	inline WeaponData getCurrentWeaponData() {
		WeaponData d;
		__try {
			if (!context::localPawn) return d;
			uintptr_t weapon_services = *reinterpret_cast<DWORD64*>(
				context::localPawn + cs2_dumper::schemas::client_dll::C_BasePlayerPawn::m_pWeaponServices);
			if (!weapon_services) return d;
			uint32_t active_weapon_handle = *reinterpret_cast<uint32_t*>(
				weapon_services + cs2_dumper::schemas::client_dll::CPlayer_WeaponServices::m_hActiveWeapon);
			if (active_weapon_handle == 0 || active_weapon_handle == 0xFFFFFFFF) return d;

			uintptr_t entity_list = *reinterpret_cast<DWORD64*>(
				context::client_module + cs2_dumper::offsets::client_dll::dwEntityList);
			if (!entity_list) return d;
			const int chunk_idx = (active_weapon_handle & 0x7FFF) >> 9;
			const int entry_idx = active_weapon_handle & 0x1FF;
			uintptr_t chunk = *reinterpret_cast<uintptr_t*>(entity_list + 0x10 + 8 * chunk_idx);
			if (!chunk) return d;
			uintptr_t weapon_entity = *reinterpret_cast<uintptr_t*>(chunk + 0x70 * entry_idx);
			if (!weapon_entity) return d;

			uintptr_t vdata = *reinterpret_cast<uintptr_t*>(weapon_entity + 0x388);
			if (!vdata) return d;
			d.damage = *reinterpret_cast<int*>(vdata + 0x820);
			d.penetration = *(float*)(vdata + 0x82C);
			d.rangeModifier = *(float*)(vdata + 0x834);
			 
			return d;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			return d;
		}
	}
	
}