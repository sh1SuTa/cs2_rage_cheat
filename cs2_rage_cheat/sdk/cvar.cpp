
#include "cvar.h"

convar* ccvar::find(const char* name)
{
	if (name == nullptr || name[0] == '\0')
		return nullptr;

	
	if (game->client_module == 0)
		return nullptr;

	void** vft = nullptr;
	__try
	{
		vft = *reinterpret_cast<void***>(this);
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return nullptr;
	}

	if (vft == nullptr)
		return nullptr;

	// ① 槽 11 FindVarIndex：(this, out*, name, 0) → out[0]=16 位 cvar 索引
	//（不存在=0xFFFFFFFF；idx==0 可能是合法 convar，不排除）
	unsigned char out[0x20];
	std::memset(out, 0xFF, sizeof(out));

	__try
	{
		reinterpret_cast<void* (__fastcall*)(void*, void*, const char*, int)>(vft[11])(this, out, name, 0);
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return nullptr;
	}

	uint32_t idx = 0;
	std::memcpy(&idx, out, sizeof(idx));
	if (idx > 0xFFFF)
		return nullptr;

	// ② 索引→ConVar 数据：(out2*, idx, -1, 0) → out2 = {idx, ConVar 数据指针}
	unsigned char out2[0x30];
	std::memset(out2, 0, sizeof(out2));

	__try
	{
		DWORD64 client_module = (DWORD64)game->client_module;
		reinterpret_cast<void* (__fastcall*)(void*, void*, int, int)>(client_module + offsets::client::cvar_from_index)(out2, reinterpret_cast<void*>(static_cast<uintptr_t>(idx)), -1, 0);
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return nullptr;
	}

	convar* cvar = nullptr;
	std::memcpy(&cvar, out2 + sizeof(void*), sizeof(cvar));

	// ③ 合理性校验 + 名称复核：链路任何一环过期都宁可返回 null
	if (reinterpret_cast<uintptr_t>(cvar) <= 0x10000 || reinterpret_cast<uintptr_t>(cvar) >= 0x7FFFFFFFFFFFull)
		return nullptr;

	__try
	{
		if (cvar->name == nullptr || std::strcmp(cvar->name, name) != 0)
			cvar = nullptr;
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		cvar = nullptr;
	}

	return cvar;
}

void sdk::init_cvar()
{
	sdk::Cvar=Capture<ccvar>(pTier0RegisterList, "VEngineCvar00");
	
}
