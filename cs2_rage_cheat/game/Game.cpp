#include"Game.h"
std::uint8_t* find_swap_chain_slot(const std::uint8_t* code, std::size_t code_size,
	const std::uint8_t* module, std::size_t module_size, bool* linked_list = nullptr)
{
	struct pattern_t { const char* bytes; std::size_t displacement; std::size_t end; bool list; };
	constexpr pattern_t patterns[] = {
		// Supplied renderer: RVA 0x2ba56 -> list storage slot 0x496058.
		// CreateSwapChain (0x3f320) and list traversal (0x338a0) confirm 16-byte entries.
		{ "48 89 2D ? ? ? ? 66 0F 7F 05 ? ? ? ? FF 15 ? ? ? ? 48 8D 0D", 3, 7, true },
		// Historical layouts; keep both RIP displacements wildcarded.
		{ "66 0F 7F 05 ? ? ? ? 66 0F 7F 0D ? ? ? ? 48 89 35", 4, 8, false },
		{ "66 0F 7F 0D ? ? ? ? 48 8B F7 66 0F 7F 05 ? ? ? ?", 4, 8, false },
	};
	std::uint8_t* slot = nullptr;
	bool slot_is_list = false;
	if (linked_list)
		*linked_list = false;
	for (const auto& pattern : patterns)
	{
		std::uint8_t bytes[64]{};
		char mask[64]{};
		const auto count = MEM::PatternToBytes(pattern.bytes, bytes, mask);
		const auto matches = MEM::FindPatternAllOccurrencesEx(code, code_size, bytes, count, mask);
		if (matches.empty())
			continue;
		if (matches.size() != 1)
		{
			OutputDebugStringA("[Fatality]: swap-chain pattern is ambiguous！ initialization stopped.\n");
			return nullptr;
		}
		std::int32_t displacement = 0;
		std::memcpy(&displacement, matches.front() + pattern.displacement, sizeof(displacement));
		//RIP = 起始地址+下一条指令+偏移
		const auto address = (reinterpret_cast<std::uintptr_t>(matches.front()))
			+ pattern.end + displacement;
		const auto module_base = reinterpret_cast<std::uintptr_t>(module);
		if (module_size < sizeof(void*) || address < module_base || address - module_base > module_size - sizeof(void*))
		{
			OutputDebugStringA("[Fatality]: swap-chain RIP target is outside the renderer module！\n");
			return nullptr;
		}
		auto candidate = reinterpret_cast<std::uint8_t*>(address);
		if (pattern.list && (module_size < 24 || address - module_base < 8 || address - module_base > module_size - 16))
		{
			OutputDebugStringA("[Fatality]: swap-chain list metadata is outside the renderer module.\n");
			return nullptr;
		}
		if (slot && (slot != candidate || slot_is_list != pattern.list))
		{
			OutputDebugStringA("[Fatality]: swap-chain patterns resolve to different slots.\n");
			return nullptr;
		}
		slot = candidate;
		slot_is_list = pattern.list;
	}
	if (linked_list)
		*linked_list = slot_is_list;
	if (!slot)
		OutputDebugStringA("[Fatality]: no supported swap-chain pattern in rendersystemdx11.dll; renderer binary verification is required.\n");
	return slot;

}
template <typename T>
bool read_swap_chain_value(const void* address, T& value)
{
	SIZE_T bytes_read = 0;
	return address && ReadProcessMemory(GetCurrentProcess(), address, &value, sizeof(value), &bytes_read)
		&& bytes_read == sizeof(value);
}
ISwapChainDx11* read_ready_swap_chain(const void* slot, bool linked_list = false)
{
	ISwapChainDx11** pointer = nullptr;
	ISwapChainDx11* chain = nullptr;
	IDXGISwapChain* dxgi_chain = nullptr;
	void** vtable = nullptr;
	void* present = nullptr;
	// The current renderer stores active swap chains in a linked list, not a plain pointer vector.
	if (!read_swap_chain_value(slot, pointer) || !pointer)
		return nullptr;
	const void* entry = pointer;
	if (linked_list)
	{
		const auto metadata = static_cast<const std::uint8_t*>(slot);
		std::int32_t count = 0, head = -1;
		std::uint32_t capacity = 0;
		if (!read_swap_chain_value(metadata - 8, count) ||
			!read_swap_chain_value(metadata - 4, capacity) ||
			!read_swap_chain_value(metadata + 8, head) || head < 0 || head >= count ||
			static_cast<std::uint32_t>(head) >= (capacity & 0x7fffffffU))
			return nullptr;
		entry = reinterpret_cast<const std::uint8_t*>(pointer) + static_cast<std::size_t>(head) * 16;
	}
	// Failed/stale pointer reads return false instead of being dereferenced.
	if (!read_swap_chain_value(entry, chain) || !chain ||
		!read_swap_chain_value(&chain->pDXGISwapChain, dxgi_chain) || !dxgi_chain ||
		!read_swap_chain_value(dxgi_chain, vtable) || !vtable ||
		!read_swap_chain_value(vtable + 8, present) || !present)
		return nullptr;
	MEMORY_BASIC_INFORMATION info{};
	if (!VirtualQuery(present, &info, sizeof(info)) || info.State != MEM_COMMIT || (info.Protect & PAGE_GUARD))
		return nullptr;
	const auto protection = info.Protect & 0xff;
	if (protection != PAGE_EXECUTE && protection != PAGE_EXECUTE_READ &&
		protection != PAGE_EXECUTE_READWRITE && protection != PAGE_EXECUTE_WRITECOPY)
		return nullptr;
	return chain;
}
ISwapChainDx11* resolve_swap_chain() {
	HMODULE renderer = nullptr;
	const auto module_deadline = GetTickCount64() + 5000;
	do
	{
		renderer = GetModuleHandleW(RENDERSYSTEM_DLL);
		if (renderer)
			break;
		Sleep(100);
	} while (GetTickCount64() < module_deadline);
	if (!renderer)
	{
		OutputDebugStringA("[Fatality]: rendersystemdx11.dll is not loaded after 5 seconds; check renderer selection/loading.\n");
		return nullptr;
	}
	std::uint8_t* code = nullptr;
	std::size_t code_size = 0;
	if (!MEM::GetSectionInfo(renderer, ".text", &code, &code_size))
	{
		OutputDebugStringA("[Fatality]: renderer .text section is unavailable.\n");
		return nullptr;
	}
	const auto module = reinterpret_cast<const std::uint8_t*>(renderer);
	const auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(module);
	const auto nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(module + dos->e_lfanew);
	bool linked_list = false;
	const auto slot = find_swap_chain_slot(code, code_size, module, nt->OptionalHeader.SizeOfImage, &linked_list);
	if (!slot)
		return nullptr;
	const auto chain_deadline = GetTickCount64() + 5000;
	do
	{
		if (const auto chain = read_ready_swap_chain(slot, linked_list))
		{
			return chain;
		}
		Sleep(100);
	} while (GetTickCount64() < chain_deadline);
	OutputDebugStringA("[CS2]: swap-chain slot found, but pointer chain/0x170 DXGI layout is not ready or valid after 5 seconds.\n");
	return nullptr;
	
}
//只做初始化基地址和模式扫描
void Game::init()
{
	this->SwapChain = resolve_swap_chain();
	client_module = GetModuleHandleA("client.dll");
	context::client_module = reinterpret_cast<DWORD64>(client_module);
	if (!client_module)
	{
		MessageBoxA(nullptr, "client.dll not found", "Error", MB_ICONERROR);
		return;
	}
	engine_module = GetModuleHandleA("engine2.dll");
	OverrideView = MEM::FindPattern(CLIENT_DLL, pattern::client::OverrideView.data());
	{
		char szBuffer[128];
		wsprintfA(szBuffer, "[CS2]: override_view rva=%p %s\n", static_cast<void*>(OverrideView),
			OverrideView ? "TRUE" : "MISMATCH");
		OutputDebugStringA(szBuffer);
	}
	pTier0RegisterList = GetRegisterList(L"tier0.dll");
	if (pTier0RegisterList == nullptr)
		OutputDebugStringA("[CS2] pTier0RegisterList为空");
	const auto vtable = *reinterpret_cast<void* const*>(game->SwapChain->pDXGISwapChain);
	present_target = static_cast<void* const*>(vtable)[8];

	FrameStageNotify=MEM::FindPattern(CLIENT_DLL, pattern::client::FrameStageNotify.data());
	{
		char szBuffer[128];
		sprintf_s(szBuffer, "[CS2]: FrameStageNotify rva=%p %s\n", static_cast<void*>(FrameStageNotify),
			FrameStageNotify ? "TRUE" : "MISMATCH");
		OutputDebugStringA(szBuffer);
	}
	create_move = MEM::FindPattern(CLIENT_DLL, pattern::client::CreateMove.data());
	{
		char szBuffer[128];
		wsprintfA(szBuffer, "[CS2]: CreateMove rva=%p %s\n", static_cast<void*>(create_move),
			create_move ? "TRUE" : "MISMATCH");
		OutputDebugStringA(szBuffer);
	}
	
	TraceBullet_fn = reinterpret_cast<fnTraceBullet>(MEM::FindPattern(CLIENT_DLL, offsets::client::traceBullet));
	{
		char szBuffer[128];
		wsprintfA(szBuffer, "[CS2]: TraceBullet_fn rva=%p %s\n", static_cast<void*>(TraceBullet_fn),
			TraceBullet_fn ? "TRUE" : "MISMATCH");
		OutputDebugStringA(szBuffer);
	}
	TraceBulletCtor = reinterpret_cast<fnTraceBulletCtor>(reinterpret_cast<DWORD64>(game->client_module) + 0x880530);
	TraceBulletReset_target = reinterpret_cast<fnTraceBulletReset>(MEM::FindPattern(CLIENT_DLL, TraceBulletReset_code));
	traceBullet_dataInit = reinterpret_cast<fnTraceBulletInit>(MEM::FindPattern(CLIENT_DLL, offsets::client::traceBulletDataInit));
	TraceFilterInit = reinterpret_cast<fnTraceFilterInit>(MEM::FindPattern(CLIENT_DLL, offsets::client::traceFilter_init));
	TraceBulletDamage = reinterpret_cast<TraceBulletDamageFn>(MEM::FindPattern(CLIENT_DLL, offsets::client::TraceBulletDamage));

	fillCmdAngles = reinterpret_cast<void*>(reinterpret_cast<DWORD64>(game->client_module) + offsets::client::csgoinput_fill_cmd_angles);

	context::localController = *reinterpret_cast<DWORD64*>(reinterpret_cast<DWORD64>(game->client_module) + cs2_dumper::offsets::client_dll::dwLocalPlayerController);
	context::localPawn = *reinterpret_cast<DWORD64*>(reinterpret_cast<DWORD64>(game->client_module) + cs2_dumper::offsets::client_dll::dwLocalPlayerPawn);
	{
		char szBuffer[128];
		wsprintfA(szBuffer, "[CS2]: context::localPawn rva=%llx %s\n", context::localPawn,
			context::localPawn ? "TRUE" : "MISMATCH");
		OutputDebugStringA(szBuffer);
	}
	
}


bool read_local_velocity(vector* vel)
{

	__try
	{
		if (!context::localPawn) {
			context::localPawn = *reinterpret_cast<DWORD64*>(
				context::client_module
				+ cs2_dumper::offsets::client_dll::dwLocalPlayerPawn);
		}

		*vel = *reinterpret_cast<vector*>(
			context::localPawn + cs2_dumper::schemas::client_dll::C_BaseEntity::m_vecAbsVelocity);
		return true;
	}
	__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}