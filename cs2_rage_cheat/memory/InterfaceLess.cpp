#include"InterfaceLess.h"

CInterfaceRegister* GetRegisterList(const wchar_t* wszModuleName)
{
	HMODULE hModule = GetModuleHandleW(wszModuleName);
	if (hModule == nullptr)
		return nullptr;

	std::uint8_t* pCreateInterface = reinterpret_cast<std::uint8_t*>(MEM::GetExportAddress(hModule,"CreateInterface"));

	if (pCreateInterface == nullptr)
	{
		return nullptr;
	}

	auto solve_adress = [](std::uint8_t* nAddressBytes, std::uint32_t nRVAOffset, std::uint32_t nRIPOffset) -> std::uint8_t*
		{
			std::uint32_t nRVA = *reinterpret_cast<std::uint32_t*>(nAddressBytes + nRVAOffset);
			std::uint64_t nRIP = reinterpret_cast<std::uint64_t>(nAddressBytes) + nRIPOffset;

			return reinterpret_cast<std::uint8_t*>(nRVA + nRIP);
		};

	return *reinterpret_cast<CInterfaceRegister**>(solve_adress(pCreateInterface, 0x3, 0x7));
}
