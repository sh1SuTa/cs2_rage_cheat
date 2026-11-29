#include "steam.h"
LRESULT __stdcall WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hwnd, uMsg, wParam, lParam)) { return true; }
    return CallWindowProc(origin_wndProc, hwnd, uMsg, wParam, lParam);
}
HRESULT present(IDXGISwapChain* _this, UINT sync, UINT flags)
{
    static DWORD last_tid = 0;
    DWORD tid = GetCurrentThreadId();
    if (tid != last_tid) {
        char buf[64];
        sprintf_s(buf, "[present] thread id = %lu\n", tid);
        OutputDebugStringA(buf);
        last_tid = tid;
    }
    static bool inited = false;
    if (!inited) {
        _this->GetDevice(__uuidof(ID3D11Device), (void**)&g_pd3dDevice);
        g_pd3dDevice->GetImmediateContext(&g_pd3dContext);
        DXGI_SWAP_CHAIN_DESC sd;
        _this->GetDesc(&sd);
        g_hwnd = sd.OutputWindow;
        g_w = sd.BufferDesc.Width;
        g_h = sd.BufferDesc.Height;

        ImGui::CreateContext();
        ImGui_ImplWin32_Init(g_hwnd);
        ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dContext);
        ID3D11Texture2D* pBackBuffer{};

        _this->GetBuffer(0, __uuidof(ID3D11Texture2D), (LPVOID*)&pBackBuffer);
        if (pBackBuffer==0) {
            OutputDebugStringA("[CS2]: pBackBuffer=0: !.\n");
            return ((fn_present)orgin_present)(_this, sync, flags);
        }
        g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &view);
        pBackBuffer->Release();
        //origin_wndProc = (WNDPROC)SetWindowLongPtr(g_hwnd, GWLP_WNDPROC, (LONG_PTR)WndProc);
        ImGuiIO& io = ImGui::GetIO(); 
        ImGui::StyleColorsLight();
        ImFont* font = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\msyh.ttc", 18.0f, nullptr, io.Fonts->GetGlyphRangesChineseFull());
        inited = true;
    }
    ImGuiIO& io = ImGui::GetIO();
    if (showMenu) {
        // 菜单打开：允许 ImGui 管理光标（保持可见）
        io.ConfigFlags &= ~ImGuiConfigFlags_NoMouseCursorChange;
        io.MouseDrawCursor = false; // 使用系统光标，避免双光标
        ClipCursor(nullptr);   // 解锁
        ShowCursor(TRUE);
    }
    else {
        // 菜单关闭：禁止 ImGui 动光标，让游戏自己隐藏/锁定
        io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
        io.MouseDrawCursor = false;
        ShowCursor(FALSE);
    }

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    ShowImguiMenu();
    visual::run();

    ImGui::EndFrame();
    ImGui::Render();
    g_pd3dContext->OMSetRenderTargets(1, &view, nullptr);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    return ((fn_present)orgin_present)(_this, sync, flags);
}
