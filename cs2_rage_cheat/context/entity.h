#pragma once
#include<Windows.h>


#include<stdint.h>
#include <mutex>
#include<vector>
#include"../sdk/math/vector.h"
struct Entity_t
{
	DWORD64 pawn;
	DWORD64 GameSceneNode;
	vector eye;//眼睛位置
	vector pos;
	vector viewOffset;//视角偏移，站立一般是（0，0，68.5）左右
	vector angle;//视角X=pitch，Y=yaw，Z=roll
    byte team;
	int health;
    int armor;
    vector bone_list[30];//27为视角射线，头7，左眼25，右眼26
};
inline DWORD64 *play_controller = nullptr;

inline float g_w, g_h;
struct Bone_joint_t
{
    vector pos;   // +0x00 世界坐标
    float scale;       // +0x0C
    char pad[0x10];
};
struct EspEntry {
    uint8_t    team = 0;
    int    health = 0;
    vector origin = {};
    
    vector bone_list[30];//27为视角射线，头7，左眼25，右眼26
    char   name[128] = {};
};

struct EspFrame {
    std::vector<EspEntry> enemies;    // 这一帧所有敌人的纯数据
    float view_matrix[4][4]{};      // 这一帧的视图矩阵，Present 里 world_to_screen 用
    uint8_t  local_team = 0;              // 本地玩家队伍（可选）
    bool valid = false;               // 这一帧数据是否有效
    bool WorldToScreen(const vector& Pos, vector2d& ToPos)
    {
        float SightX = g_w * .5f;
        float SightY = g_h * .5f;

        // 预计算矩阵乘法
        float m30 = view_matrix[3][0], m31 = view_matrix[3][1], m32 = view_matrix[3][2], m33 = view_matrix[3][3];
        float m00 = view_matrix[0][0], m01 = view_matrix[0][1], m02 = view_matrix[0][2], m03 = view_matrix[0][3];
        float m10 = view_matrix[1][0], m11 = view_matrix[1][1], m12 = view_matrix[1][2], m13 = view_matrix[1][3];

        float View = m30 * Pos.x + m31 * Pos.y + m32 * Pos.z + m33;

        if (View <= 0.01f)
            return false;

        float invView = 1.0f / View;
        ToPos.x = SightX + (m00 * Pos.x + m01 * Pos.y + m02 * Pos.z + m03) * invView * SightX;
        ToPos.y = SightY - (m10 * Pos.x + m11 * Pos.y + m12 * Pos.z + m13) * invView * SightY;

        return true;
    }
};

inline EspFrame g_esp_frame;
inline std::mutex g_esp_mutex;
namespace context {
    inline vector targetHeadPos;
    inline DWORD64 LocalPlayerPawn;
}