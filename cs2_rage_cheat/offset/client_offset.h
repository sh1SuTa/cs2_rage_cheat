#pragma once
#include<string>
namespace offsets::client {

	constexpr inline auto cvar_from_index = 0x19B0BC0;
	constexpr auto csgoinput_fill_cmd_angles = 0xCFC6C0;//48 89 5C 24 18 55 57 41  56 48 8D 6C 24 C9 48 81 EC B0 00 00 00
	inline std::string traceFilter_init = "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC ? 0F B6 41 ? 33 FF 24";
	//可回退40 53 57 41 56 48 83 EC 50 8B 84 24 90 00 00 00 4C 8B F1
	inline std::string TraceBulletDamage = "40 53 57 41 56 48 83 EC 50 8B 84 24 90 00 00 00 4C 8B F1 48 81 C1 04 1D 00 00 F3 0F 11 4C 24 30 F3 0F 11 54 24 34 F3 0F 11 5C 24 38 C6 44 24 44 00 89 44 24 40 E8 ?? ?? ?? ?? 33  ";
	inline std::string traceBulletDataInit = "48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 57 41 56 41 57 48 83 EC ? F2 0F 10 02 4D 8D 71 08";
	//inline std::string traceBullet = "40 53 57 41 56 48 83 EC 50 8B 84 24"; 其实是TraceBulletDamage，只不过NL中叫它traceBullet
	inline std::string traceBullet = "48 8B C4 48 89 58 10 4C  89 48 20 55 56 57 41 54 41 55 41 56 41 57 48 8D";
	inline std::string bullet_trace_build = "48 8B C4 48 89 58 10 4C 89 48 20 55 56 57 41 54 41 55 41 56 41 57 48 8D A8 18 FF FF FF";
	inline std::string traceBullet_reBuild = "40 55 56 41 54 41 55 41 56 48 8B EC 48 81 EC 80 00 00 00 4C 8D A9 20 1C";
	inline std::string bullet_penetration = "48 8B C4 44 89 48 20 48 89 50 10 48 89 48 08 55 57 41 57 48 8D A8 78 FE FF FF";
}
constexpr inline auto tp_state_singleton = 0x223FC90;
constexpr inline auto cmd_firstperson = 0xB65820;
constexpr inline auto cmd_thirdperson = 0xB65900;
								  

										
inline std::string TraceBullet_construct = "48 89 5C 24 08 48 89 74  24 10 57 48 83 EC 20 48 8D 79 08 33 F6 C7 47 08";

inline std::string TraceBulletReset_code = "48 89 5C 24 08 48 89 74  24 10 57 48 83 EC 20 33 F6 48 8D B9 38 1C 00 00  89 B1 20 1C 00 00 48 8B";


