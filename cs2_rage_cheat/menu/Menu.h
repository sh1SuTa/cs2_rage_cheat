#pragma once
#include"imgui_d11/imgui.h"
#include"imgui_d11/imgui_impl_dx11.h"
#include"imgui_d11/imgui_impl_win32.h"
#include <chrono>
#include<Windows.h>


inline bool showMenu = true;
static int Buttonthis = 1;
void ShowImguiMenu();
namespace Menu {
	//Rage
	inline bool RageBot = true;     //开关
	inline float Fov = 100.f;       //自瞄范围
	inline bool DrawFov = false;    //绘制自瞄范围
	inline bool silentEnable = false;    
	inline int Aimplace = 6;    //自瞄部位
	inline int damage = 100;    //最小伤害
	inline int Aimkey = 5;      //自瞄热键
	inline bool automatic_fire = true;      //自动开火
	inline bool autoStop = true;      //自动急停
	//视觉区
	inline bool Team;       //是否绘制队友
	inline bool third_person=false;       
	inline int third_distance=180.f;
	inline int box = 1;        //方框
	inline bool Health;		//血量
	inline bool Skeleton = false;	//骨骼
	inline int 绘制骨骼类型 = 3;// 0：开发骨骼，3：正常骨骼
	inline bool 视野角度启用 = false;
	inline int 视野角度 = 90;
	inline bool 旋转启用;
	inline bool damageEable=true;
}