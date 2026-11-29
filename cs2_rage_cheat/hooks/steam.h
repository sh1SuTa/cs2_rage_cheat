#pragma once
#include <chrono>
#include <cstring>
#include<Windows.h>
#include<game/Game.h>
#include<d3d11.h>
#pragma comment(lib, "d3d11.lib")
#include"imgui_d11/imgui.h"
#include"imgui_d11/imgui_impl_dx11.h"
#include"imgui_d11/imgui_impl_win32.h"
#include"../menu/Menu.h"
#include"../game/visuals.h"
inline void* orgin_present = nullptr;
using fn_present = HRESULT(__stdcall*)(IDXGISwapChain* chain, UINT sync, UINT flags);
HRESULT present(IDXGISwapChain* chain, UINT sync, UINT flags);
static ID3D11Device* g_pd3dDevice = nullptr;
static ID3D11DeviceContext* g_pd3dContext = nullptr;
static HWND g_hwnd = nullptr;

static ID3D11RenderTargetView* view = nullptr;

inline WNDPROC origin_wndProc;
extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);
LRESULT __stdcall WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);