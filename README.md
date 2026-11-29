game放作弊的运行逻辑
hooks放作弊对要hook的函数的主要实现
sdk放游戏的结构体，引擎类
其中hooks高度依赖game（game/hook\_manager除外），但其他文件不得依赖hooks。game可以依赖sdk。但sdk不能依赖其他文件只能依赖工具比如memory
后期可把aim esp rage放到feature文件夹

cs2_rage_cheat/
├── src/
│ ├── core/ ← Layer 0：无任何业务依赖
│ │ ├── types.h Vector / QAngle / Vec2 / Matrix
│ │ ├── math.h / math.cpp angle\_vectors、calc\_angle、world\_to\_screen、normalize
│ │ ├── memory.h / memory.cpp ReadMemory、GetModuleBase、FindPattern、GetSectionInfo、PatternToBytes
│ │ ├── log.h / log.cpp log\_fmt、OutputDebugString 包装
│ │ ├── hash.h FNV / constexpr hash（SCHEMA 宏用）
│ │ └── assert.h CS\_ASSERT
│ │
│ ├── sdk/ ← Layer 1：只依赖 core
│ │ ├── schema/ cs2_dumper 生成的 client_dll.hpp / offsets.hpp
│ │ ├── structs/ C\_BaseEntity、C\_CSPlayerPawn、CGameSceneNode、CUserCmd、CBaseUserCmdPB、CCSGOInput、CViewSetup
│ │ ├── entity\_system.h/.cpp 实体列表、GetEntityByIndex、GetEntityFromHandle
│ │ ├── cvar\_system.h/.cpp FindConVar、CvarRef
│ │ ├── input\_system.h/.cpp GetCUserCmd、GetGlobalVars
│ │ ├── weapon\_vdata.h/.cpp resolve\_vdata、get\_base\_damage
│ │ ├── trace.h/.cpp TraceFilter、TraceBullet、TraceBulletCtor、TraceFilterInit、make\_bullet\_filter
│ │ └── swapchain.h/.cpp resolve\_swap\_chain、read\_ready\_swap\_chain
│ │
│ ├── context/ ← Layer 2a：共享状态（依赖 core + sdk）
│ │ ├── globals.h/.cpp g\_client\_base、g\_game、g\_settings、g\_esp\_mutex、g\_esp\_frame
│ │ ├── game.h/.cpp Game 类（client\_module、local\_pawn、local\_controller、local\_team）
│ │ ├── settings.h/.cpp Settings（esp、aimbot、antiaim 配置）
│ │ └── esp\_frame.h/.cpp EspEntry、EspFrame 快照
│ │
│ ├── features/ ← Layer 2b：特性（依赖 core + sdk + context）
│ │ ├── esp/ esp\_collector（FSN 里调）、esp\_renderer（Present 里调）
│ │ ├── ragebot/ ragebot.cpp（瞄准、强制开火、静默）
│ │ ├── antiaim/ antiaim.cpp
│ │ ├── wallbang/ wallbang.cpp（CalculateWallbangDamage）
│ │ ├── thirdperson/ thirdperson.cpp
│ │ └── misc/ bhop、auto\_strafe
│ │
│ ├── hooks/ ← Layer 2c：hook 实现（依赖 features + context）
│ │ ├── hook\_manager.h/.cpp install\_all、detach、回滚
│ │ ├── create\_move.h/.cpp
│ │ ├── present.h/.cpp ImGui 初始化、渲染
│ │ ├── frame\_stage\_notify.h/.cpp
│ │ ├── override\_view\.h/.cpp
│ │ └── wnd\_proc.h/.cpp
│ │
│ ├── menu/ ← Layer 2d：UI（依赖 context + settings）
│ │ ├── menu.h/.cpp
│ │ ├── style.h/.cpp
│ │ └── fonts.h/.cpp
│ │
│ └── dllmain.cpp DLL 入口（CreateThread → init）
│
└── output/ cs2\_dumper 生成物
