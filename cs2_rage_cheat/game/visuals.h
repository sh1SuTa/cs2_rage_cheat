#pragma once
#include<stdint.h>
#include"../context/entity.h"
#include"../menu/Menu.h"
#include"../context/game.h"
namespace visual {
	
	void run();
	bool The2DBoxsize(const vector& Pos, vector2d& box1, vector2d& box2);
	void RenderBox(vector2d box1, vector2d box2);
}