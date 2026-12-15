#pragma once
//只导入Game中的基地址，client中的HOOK函数，应该考虑放在HOOK中
#include"../minhook/minhook.h"
#include"../game/Game.h"
#include"../hooks/client.h"
#include"../hooks/steam.h"
#include<list>
#include<thread>
class HookManager {
public:
	void detach();
	void init(Game game);
};
