#pragma once
#include<Windows.h>
#include"../sdk/math/vector.h"
#include"../output/offsets.hpp"
#include"../output/client_dll.hpp"
namespace context {
	inline DWORD64 client_module;
	inline DWORD64 localPawn;
	inline DWORD64 localController;
	inline float wallDamage;
	using GetCtx_t = void* (__fastcall*)(int idx);
	
    
}