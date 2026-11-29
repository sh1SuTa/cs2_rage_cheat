#pragma once
#include"../memory/memory.h"
#include"color.h"
#include"math/vector.h"
#include"../offset/client_offset.h"
#include"../game/Game.h"
union cvar_value_t
{
	bool i1;
	short i16;
	uint16_t u16;
	int i32;
	uint32_t u32;
	int64_t i64;
	uint64_t u64;
	float fl;
	double db;
	const char* sz;
	color clr;
	vector2d vec2;
	vector vec3;
	vector4d vec4;
	QAngle ang;
};
struct convar
{
	const char* name; // 0x0000
	convar* next; // 0x0008
	MEM_PAD(0x10); // 0x0010
	const char* description; // 0x0020
	uint32_t type; // 0x0028
	uint32_t registered; // 0x002C
	uint32_t flags; // 0x0030
	MEM_PAD(0x24); // 0x0034（min/max 等未解码字段）
	// @note: read-only, modify with caution
	cvar_value_t value; // 0x0058
};
struct ccvar
{
	convar* find(const char* name);
};
namespace sdk {
	inline ccvar* Cvar = nullptr;//其他地方如果要用可考虑提升到Game.h

	
	void init_cvar();
}
#define var(name) auto name = sdk::Cvar->find(#name)