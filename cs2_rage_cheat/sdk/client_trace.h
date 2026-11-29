#pragma once
#include"math/vector.h"
#include"../output/offsets.hpp"
#include"client_weapon.h"

#include<string>
#include <basetsd.h>
#include <excpt.h>
#include <debugapi.h>
struct alignas(8) TraceBulletObj {
    char     pad_0000[0x08];
    void* inline_vector_ptr;     // +0x08
    uint32_t capacity;              // +0x10 = 0x80
    uint32_t flags;                 // +0x14 = 0x80000000
    char     pad_0018[0x1C00];      // +0x18 ~ +0x1C17
    uint8_t  flag_1C18;             // +0x1C18
    char     pad_001C19[0x07];      // +0x1C19
    int32_t  layer_count;           // +0x1C20
    char     pad_001C24[0x04];      // +0x1C24
    void* second_vector;         // +0x1C28
    uint32_t second_capacity;       // +0x1C30 = 8
    uint32_t second_flags;          // +0x1C34
    char     pad_001C38[0xD8];      // +0x1C38 ~ +0x1D0F
    float    damage_scale;          // +0x1D10 = 1.0f
    uint8_t  flag_1D14;             // +0x1D14
    char     pad_001D15[0x4B];      // +0x1D15 ~ +0x1D5F
};
static_assert(sizeof(TraceBulletObj) == 0x1D60, "size");
static_assert(alignof(TraceBulletObj) == 8, "align");

using TraceBulletDamageFn = void(__fastcall*)(TraceBulletObj*, float, float, float, int, int, void*);//a2:*(float*)(vdata + 0x82C),a3距离衰减*(float*)(vdata + 0x834)
inline TraceBulletDamageFn TraceBulletDamage;   

struct PenetrationLayer {   // 24 字节
	char  pad_0000[0x04];
	float penetration;      // +0x04，1.0f = 完全贯穿
	float damage;           // +0x08
	int   hitgroup;         // +0x0C（或 surface index）
	char  pad_0010[0x08];
};
static_assert(sizeof(PenetrationLayer) == 0x18, "size");

struct alignas(16) TraceFilter {
	char data[0x50];
};
static_assert(sizeof(TraceFilter) >= 0x48);

using fnTraceFilterInit = void(__fastcall*)(
	void* filter,      // rcx: filter 对象
	void* pass_ent,    // rdx: 发起实体
	uint32_t    contents,    // r8d: 碰撞掩码
	uint8_t     category,    // r9b: trace 类别
	uint8_t     hit_type     // [rsp+0x20]: 第 5 参数
	);
inline fnTraceFilterInit TraceFilterInit = nullptr;
inline TraceFilter make_bullet_filter(void* local_pawn)
{
	TraceFilter f{};
	// 零初始化
	memset(f.data, 0, sizeof(f.data));

	// 第5参数 0xF 需要栈上传，IDA 里是 [rsp+0x20]
	// C++ 里可以用可变参数或 __fastcall 的栈参数
	TraceFilterInit(
		f.data,           // filter*
		local_pawn,         // 发起实体（本地玩家 pawn）
		0x1C300B,         // contents/碰撞掩码（bullet）
		3,                // category（bullet）
		0xF               // hit type（第 5 参数，栈上传）
	);

	// 改两个字段
	f.data[0x39] |= 2;                                     // flag
	*reinterpret_cast<uint64_t*>(f.data + 0x10) |= 0x4000000000ULL;  // mask bit 38

	return f;
}

using fnTraceBullet = __int64(__fastcall*)(
	void* trace_obj,   // 0x1d60 字节对象
	vector* out_pos,     // 输出参数 命中点
	vector* start,       // 起点
	vector* dir,         // 方向
	void* filter,      // 过滤器
	int          max_pen      // 最大穿透层数
	);
inline fnTraceBullet TraceBullet_fn = nullptr;

using fnTraceBulletCtor = void(__fastcall*)(void* obj);
inline fnTraceBulletCtor TraceBulletCtor = nullptr;

using fnTraceBulletReset = void(__fastcall*)(void* obj);
inline fnTraceBulletReset TraceBulletReset_target = nullptr;

using fnTraceBulletInit = char(__fastcall*)(
	void* obj,        // TraceBullet 对象（0x1d60 字节）
	vector* start,      // 起点
	vector* dir,        // 方向
	void* filter,     // filter 指针
	int          max_pen,    // 最大穿透层数
	char         active      // 1 = 正常开火，0 = 预测路径
	);
inline fnTraceBulletInit traceBullet_dataInit;
struct Lay {                 // 0x18
	float   dist;            // +0x00 层修正量(before)
	float   pen;             // +0x04 穿过=材质/厚度修正；挡下=1.0f
	float   dmg;             // +0x08 TraceBulletDamage 后的累计伤害
	int32_t pensLeft;        // +0x0C 剩余穿透次数（不是 hitgroup）
	uint16_t surfIdx;        // +0x10 (0x7fff 掩码)
	uint16_t surfSeq;        // +0x12
	uint16_t flags;          // +0x14
	uint16_t pad;            // +0x16
};
 bool CalculateWallbangDamage(const vector& eye_pos,
	const vector& target_head, DWORD64 clientAddress, float& outDamage);