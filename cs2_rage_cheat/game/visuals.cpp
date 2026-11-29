#include "visuals.h"

void visual::run()
{
	//std::lock_guard lock(g_esp_mutex);
	std::vector<EspEntry> enemies = g_esp_frame.enemies;

	auto drawList = ImGui::GetForegroundDrawList();
	for (const auto& e : enemies) {
		// e 是 const EspEntry&，不拷贝
		if (Menu::box==1) {
			vector2d box1, box2;
			The2DBoxsize(e.origin, box1, box2);
			visual::RenderBox(box1, box2);
		}if (Menu::绘制骨骼类型 == 0) {
			vector2d screen;
			for (UINT i = 0; i < 30; i++)
			{
				if (!g_esp_frame.WorldToScreen(e.bone_list[i], screen)) {
					continue;
				}
				char SkeletonText[24];
				sprintf_s(SkeletonText,  "%.d", i);
				drawList->AddText({ screen.x, screen.y }, ImColor(78, 173, 0), SkeletonText);
			}
			
		}if (Menu::damageEable) {
			vector2d screen;
			g_esp_frame.WorldToScreen(context::targetHeadPos, screen);
			std::string s = std::to_string(static_cast<int>(context::wallDamage));
			drawList->AddText({ screen.x, screen.y }, ImColor(255, 153, 153), s.c_str());
		}
	}
}

bool visual::The2DBoxsize(const vector& Pos, vector2d& box1, vector2d& box2)
{
	vector2d feet_screenPos;
	vector2d head_screenPos;
	if (!g_esp_frame.WorldToScreen(Pos, feet_screenPos))return false;
	vector headOffset = vector(0.f, 0.f, 70.f);
	auto hPos = Pos + headOffset;
	if (!g_esp_frame.WorldToScreen(hPos, head_screenPos))return false;
	box1.x = head_screenPos.x - (feet_screenPos.y - head_screenPos.y) / 4;
	box1.y = head_screenPos.y;
	box2.x = feet_screenPos.x + (feet_screenPos.y - head_screenPos.y) / 4;
	box2.y = feet_screenPos.y;
	return true;
}

void visual::RenderBox(vector2d box1, vector2d box2)
{
	ImDrawList* drawList = ImGui::GetForegroundDrawList();
	// 绘制上边框（蓝色和粉色）
	drawList->AddLine(
		{ box1.x,box1.y },
		{ box2.x, box1.y },
		ImColor(0, 153, 255) // 蓝色
	);
	drawList->AddLine(
		{ box1.x + (box2.x - box1.x) * 0.5f, box1.y },
		{ box2.x, box1.y },
		ImColor(255, 192, 203) // 粉色
	);

	// 绘制左边框（蓝色到白色）
	drawList->AddLine(
		{ box1.x, box1.y },
		{ box1.x, box2.y },
		ImColor(0, 153, 255) // 蓝色
	);
	drawList->AddLine(
		{ box1.x, box1.y + (box2.y - box1.y) * 0.5f },
		{ box1.x, box2.y },
		ImColor(255, 255, 255) // 白色
	);

	// 绘制右边框（粉色到白色）
	drawList->AddLine(
		{ box2.x, box1.y },
		{ box2.x, box2.y },
		ImColor(255, 192, 203) // 粉色
	);
	drawList->AddLine(
		{ box2.x, box1.y + (box2.y - box2.y) * 0.5f },
		{ box2.x, box2.y },
		ImColor(255, 255, 255) // 白色
	);

	// 绘制下边框（白色到粉色）
	drawList->AddLine(
		{ box1.x, box2.y },
		{ box2.x, box2.y },
		ImColor(255, 255, 255) // 白色
	);
	drawList->AddLine(
		{ box2.x - (box2.x - box1.x) * 0.5f, box2.y },
		{ box2.x, box2.y },
		ImColor(255, 192, 203) // 粉色
	);
}


