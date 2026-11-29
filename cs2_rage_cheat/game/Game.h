#pragma once
//只导入工具
#include"../memory/memory.h"
#include"../minhook/minhook.h"
#include"../offset/client_offset.h"
#include"../memory/InterfaceLess.h"
#include"../sdk/math/vector.h"
#include"../sdk/client_trace.h"
#include"../context/game.h"
#include<Windows.h>
struct IDXGISwapChain;
struct ISwapChainDx11
{
	MEM_PAD(0x170);
	IDXGISwapChain* pDXGISwapChain;
};
class Game//只放公用的，避免导入其他头文件
{
public:
	ISwapChainDx11* SwapChain = nullptr;
	WNDPROC pOldWndProc = nullptr;
	HWND hWindow = nullptr;
	void* client_module = nullptr;
	void* engine_module= nullptr;
	void* base = nullptr;
	uint8_t* OverrideView = nullptr;
	void* FrameStageNotify = nullptr;
	void* present_target = nullptr;
	void* create_move = nullptr;
	void* ProcessBullet_target = nullptr;
	void* fillCmdAngles = nullptr;
	
	void init();
	

	

private:

};
ISwapChainDx11* resolve_swap_chain();
__declspec(noinline) bool read_local_velocity(vector* vel);
inline Game* game;






