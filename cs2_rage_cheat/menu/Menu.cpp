#include"Menu.h"

void ShowImguiMenu()
{
    //显示\隐藏菜单 INS键
    static std::chrono::time_point LastTimePoint = std::chrono::steady_clock::now();
    auto CurTimePoint = std::chrono::steady_clock::now();
    if (GetAsyncKeyState(VK_INSERT) &&
        (CurTimePoint - LastTimePoint >= std::chrono::milliseconds(200)))
    {
        showMenu = !showMenu;
        LastTimePoint = CurTimePoint;
    }


    //绘制菜单

    if (showMenu)
    {
        ImGui::Begin("开挂会被服务器ben掉的。");

        if (ImGui::Button("Rage", { 80,25 }))
        {
            Buttonthis = 1;

        }
        ImGui::SameLine(NULL, 15.f);  //不换行
        if (ImGui::Button("视觉", { 80,25 }))
        {
            Buttonthis = 2;

        }
        ImGui::SameLine(NULL, 15.f);   //不换行
        if (ImGui::Button("杂项", { 80,25 }))
        {
            Buttonthis = 3;
        }
        //绘制菜单
        if (Buttonthis == 1)
        {
            ImGui::TextColored(ImColor(255, 0, 0, 47), "RageBot(+)");
            ImGui::Checkbox("RageBot开关", &Menu::RageBot);
            ImGui::SliderFloat("FOV", &Menu::Fov, 1.f, 180.f, "%.0f");
            ImGui::Checkbox("绘制FOV", &Menu::DrawFov);
            ImGui::Checkbox("静默瞄准", &Menu::silentEnable);
            ImGui::Checkbox("自动开火", &Menu::automatic_fire);
            ImGui::Checkbox("自动急停", &Menu::autoStop);
            ImGui::RadioButton("头", &Menu::Aimplace, 7);
            ImGui::SameLine(NULL, 15.f);
            ImGui::RadioButton("胸", &Menu::Aimplace, 3);
            ImGui::SameLine(NULL, 15.f);
            ImGui::RadioButton("肚", &Menu::Aimplace, 1);
            ImGui::SliderInt("最小伤害",&Menu::damage, 10, 100, "%d HP");
            ImGui::RadioButton("侧键", &Menu::Aimkey, 5);
            ImGui::SameLine(NULL, 15.f);
            ImGui::RadioButton("左键", &Menu::Aimkey, 1);
            ImGui::SameLine(NULL, 15.f);
            ImGui::RadioButton("Shift", &Menu::Aimkey, VK_SHIFT);
        }
        if (Buttonthis == 2)
        {
            ImGui::TextColored(ImColor(0, 217, 255), "视觉(O)");
            ImGui::Checkbox("队伍", &Menu::Team);
            ImGui::Checkbox("第三人称", &Menu::third_person);
            ImGui::SliderInt("第三人称 distance", &Menu::third_distance,40,180);
            ImGui::RadioButton("关闭", &Menu::box, 0);
            ImGui::SameLine(NULL, 15.f);
            ImGui::RadioButton("方框", &Menu::box, 1);
            ImGui::SameLine(NULL, 15.f);
            ImGui::RadioButton("自适应方框", &Menu::box, 2);
            ImGui::Checkbox("血量", &Menu::Health);
            ImGui::Checkbox("骨骼", &Menu::Skeleton);
            ImGui::Checkbox("启用FOV(请务必在对局中)", &Menu::视野角度启用);
            ImGui::SliderInt("视野FOV角度", &Menu::视野角度, 10, 170);
            ImGui::Checkbox("伤害预测", &Menu::damageEable);
        }
        if (Buttonthis == 3)
        {
            ImGui::TextColored(ImColor(128, 128, 128), "杂项(?)");
            ImGui::RadioButton("开发者骨骼", &Menu::绘制骨骼类型, 0);
            ImGui::SameLine(NULL, 15.f);
            ImGui::RadioButton("正常骨骼", &Menu::绘制骨骼类型, 3);
            ImGui::Checkbox("让自己转起来", &Menu::旋转启用);

        }
        ImGui::End();
    }



    // 蓝粉白主题颜色
    ImVec4 transBlue = ImVec4(0.52f, 0.78f, 0.91f, 1.0f);
    ImVec4 transPink = ImVec4(0.98f, 0.65f, 0.85f, 1.0f);
    ImVec4 transWhite = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
}
