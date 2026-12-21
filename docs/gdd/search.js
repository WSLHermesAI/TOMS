// the search list (make_gdd.py)
const GDD_INDEX = [
{
"href": "index.html",
"en": "Overview",
"zh": "總覽",
"page": "Overview"
},
{
"href": "index.html#what",
"en": "What the game is",
"zh": "遊戲是什麼",
"page": "Overview"
},
{
"href": "index.html#loop",
"en": "The core loop",
"zh": "核心循環",
"page": "Overview"
},
{
"href": "index.html#pillars",
"en": "Pillars",
"zh": "設計支柱",
"page": "Overview"
},
{
"href": "index.html#numbers",
"en": "In numbers",
"zh": "數字一覽",
"page": "Overview"
},
{
"href": "index.html#pages",
"en": "The pages",
"zh": "各頁內容",
"page": "Overview"
},
{
"href": "index.html#status",
"en": "Status",
"zh": "目前狀態",
"page": "Overview"
},
{
"href": "story.html",
"en": "Story",
"zh": "故事",
"page": "Story"
},
{
"href": "story.html#premise",
"en": "Premise",
"zh": "前提",
"page": "Story"
},
{
"href": "story.html#cast",
"en": "The cast",
"zh": "角色",
"page": "Story"
},
{
"href": "story.html#chapters",
"en": "Seven chapters",
"zh": "七章",
"page": "Story"
},
{
"href": "story.html#endings",
"en": "Endings",
"zh": "結局",
"page": "Story"
},
{
"href": "story.html#quests",
"en": "Quests",
"zh": "任務",
"page": "Story"
},
{
"href": "tower.html",
"en": "The tower",
"zh": "高塔",
"page": "The tower"
},
{
"href": "tower.html#floors",
"en": "Floors",
"zh": "樓層",
"page": "The tower"
},
{
"href": "tower.html#walk",
"en": "Walking",
"zh": "移動",
"page": "The tower"
},
{
"href": "tower.html#doors",
"en": "Keys and doors",
"zh": "鑰匙和門",
"page": "The tower"
},
{
"href": "tower.html#fog",
"en": "Fog",
"zh": "迷霧",
"page": "The tower"
},
{
"href": "tower.html#looks",
"en": "Floor looks",
"zh": "樓層外觀",
"page": "The tower"
},
{
"href": "tower.html#bosses",
"en": "Bosses and stairs",
"zh": "頭目與樓梯",
"page": "The tower"
},
{
"href": "tower.html#chests",
"en": "Locked chests",
"zh": "上鎖的寶箱",
"page": "The tower"
},
{
"href": "tower.html#run",
"en": "The tower run",
"zh": "攀塔結算",
"page": "The tower"
},
{
"href": "tower.html#list",
"en": "Every floor",
"zh": "所有樓層",
"page": "The tower"
},
{
"href": "battle.html",
"en": "Battle",
"zh": "戰鬥",
"page": "Battle"
},
{
"href": "battle.html#loop",
"en": "One fight",
"zh": "一場戰鬥",
"page": "Battle"
},
{
"href": "battle.html#screen",
"en": "The screen",
"zh": "畫面",
"page": "Battle"
},
{
"href": "battle.html#attack",
"en": "Attacking",
"zh": "攻擊",
"page": "Battle"
},
{
"href": "battle.html#defend",
"en": "A monster attacks",
"zh": "怪物攻擊",
"page": "Battle"
},
{
"href": "battle.html#break",
"en": "Break and chain",
"zh": "破防與連鎖",
"page": "Battle"
},
{
"href": "battle.html#special",
"en": "Special attacks",
"zh": "絕招",
"page": "Battle"
},
{
"href": "battle.html#skills",
"en": "Skills, spells, items",
"zh": "技能、魔法、道具",
"page": "Battle"
},
{
"href": "battle.html#end",
"en": "Winning and losing",
"zh": "勝利與失敗",
"page": "Battle"
},
{
"href": "battle.html#grade",
"en": "The grade",
"zh": "評價",
"page": "Battle"
},
{
"href": "battle.html#numbers",
"en": "The numbers",
"zh": "數值",
"page": "Battle"
},
{
"href": "damage.html",
"en": "Damage and formulas",
"zh": "傷害與公式",
"page": "Damage and formulas"
},
{
"href": "damage.html#pipe",
"en": "The pipeline",
"zh": "流程",
"page": "Damage and formulas"
},
{
"href": "damage.html#roll",
"en": "1–4: the roll",
"zh": "1–4：擲骰",
"page": "Damage and formulas"
},
{
"href": "damage.html#bar",
"en": "5: the power bar",
"zh": "5：力量條",
"page": "Damage and formulas"
},
{
"href": "damage.html#play",
"en": "6: the play",
"zh": "6：操作",
"page": "Damage and formulas"
},
{
"href": "damage.html#mult",
"en": "7: the multipliers",
"zh": "7：倍率",
"page": "Damage and formulas"
},
{
"href": "damage.html#foe",
"en": "A monster's hit",
"zh": "怪物的攻擊",
"page": "Damage and formulas"
},
{
"href": "damage.html#spell",
"en": "Spells",
"zh": "魔法",
"page": "Damage and formulas"
},
{
"href": "damage.html#ex",
"en": "Worked examples",
"zh": "計算範例",
"page": "Damage and formulas"
},
{
"href": "damage.html#code",
"en": "Where it is",
"zh": "程式位置",
"page": "Damage and formulas"
},
{
"href": "weapons.html",
"en": "Weapons",
"zh": "武器",
"page": "Weapons"
},
{
"href": "weapons.html#kinds",
"en": "How each is played",
"zh": "各武器的玩法",
"page": "Weapons"
},
{
"href": "weapons.html#list",
"en": "Every weapon",
"zh": "所有武器",
"page": "Weapons"
},
{
"href": "weapons.html#levels",
"en": "Weapon levels",
"zh": "武器等級",
"page": "Weapons"
},
{
"href": "weapons.html#ult",
"en": "Ultimates",
"zh": "絕招",
"page": "Weapons"
},
{
"href": "weapons.html#get",
"en": "Getting weapons",
"zh": "取得武器",
"page": "Weapons"
},
{
"href": "weapons.html#upgrade",
"en": "Upgrades",
"zh": "強化",
"page": "Weapons"
},
{
"href": "magic.html",
"en": "Magic",
"zh": "魔法",
"page": "Magic"
},
{
"href": "magic.html#how",
"en": "How a spell is cast",
"zh": "施法方式",
"page": "Magic"
},
{
"href": "magic.html#el",
"en": "Elements",
"zh": "元素",
"page": "Magic"
},
{
"href": "magic.html#spells",
"en": "Every spell",
"zh": "所有魔法",
"page": "Magic"
},
{
"href": "magic.html#mp",
"en": "MP",
"zh": "MP",
"page": "Magic"
},
{
"href": "magic.html#poison",
"en": "Poison",
"zh": "中毒",
"page": "Magic"
},
{
"href": "monsters.html",
"en": "Monsters",
"zh": "怪物",
"page": "Monsters"
},
{
"href": "monsters.html#about",
"en": "About monsters",
"zh": "關於怪物",
"page": "Monsters"
},
{
"href": "monsters.html#gallery",
"en": "Battle art",
"zh": "戰鬥美術",
"page": "Monsters"
},
{
"href": "monsters.html#list",
"en": "By strength",
"zh": "依強度",
"page": "Monsters"
},
{
"href": "monsters.html#moves",
"en": "Moves",
"zh": "招式",
"page": "Monsters"
},
{
"href": "monsters.html#behaviors",
"en": "Behaviours",
"zh": "行為",
"page": "Monsters"
},
{
"href": "items.html",
"en": "Items, store, smith",
"zh": "道具、商店、鐵匠",
"page": "Items, store, smith"
},
{
"href": "items.html#kinds",
"en": "Kinds",
"zh": "種類",
"page": "Items, store, smith"
},
{
"href": "items.html#list",
"en": "Every item",
"zh": "所有道具",
"page": "Items, store, smith"
},
{
"href": "items.html#store",
"en": "The store",
"zh": "商店",
"page": "Items, store, smith"
},
{
"href": "items.html#forge",
"en": "The smith and the forge",
"zh": "鐵匠與鍛造",
"page": "Items, store, smith"
},
{
"href": "items.html#skills",
"en": "Skills (功法)",
"zh": "功法",
"page": "Items, store, smith"
},
{
"href": "hero.html",
"en": "Hero growth",
"zh": "主角成長",
"page": "Hero growth"
},
{
"href": "hero.html#levels",
"en": "Levels",
"zh": "等級",
"page": "Hero growth"
},
{
"href": "hero.html#attrs",
"en": "Attributes",
"zh": "屬性",
"page": "Hero growth"
},
{
"href": "hero.html#table",
"en": "The level table",
"zh": "等級表",
"page": "Hero growth"
},
{
"href": "hero.html#weapon",
"en": "Weapon levels",
"zh": "武器等級",
"page": "Hero growth"
},
{
"href": "events.html",
"en": "Events",
"zh": "事件",
"page": "Events"
},
{
"href": "events.html#how",
"en": "How an event works",
"zh": "事件如何運作",
"page": "Events"
},
{
"href": "events.html#triggers",
"en": "Triggers",
"zh": "觸發",
"page": "Events"
},
{
"href": "events.html#actions",
"en": "Actions",
"zh": "動作",
"page": "Events"
},
{
"href": "events.html#list",
"en": "Every event",
"zh": "所有事件",
"page": "Events"
},
{
"href": "art.html",
"en": "Art and presentation",
"zh": "美術與呈現",
"page": "Art and presentation"
},
{
"href": "art.html#engine",
"en": "The engine",
"zh": "引擎",
"page": "Art and presentation"
},
{
"href": "art.html#sprites",
"en": "Map sprites",
"zh": "地圖圖片",
"page": "Art and presentation"
},
{
"href": "art.html#hero",
"en": "The hero",
"zh": "主角",
"page": "Art and presentation"
},
{
"href": "art.html#monsters",
"en": "Monster art",
"zh": "怪物美術",
"page": "Art and presentation"
},
{
"href": "art.html#floors3d",
"en": "3D floors",
"zh": "3D 樓層",
"page": "Art and presentation"
},
{
"href": "art.html#battle3d",
"en": "The 3D battle",
"zh": "3D 戰鬥",
"page": "Art and presentation"
},
{
"href": "art.html#fx",
"en": "Effects",
"zh": "特效",
"page": "Art and presentation"
},
{
"href": "art.html#ui",
"en": "The UI",
"zh": "介面",
"page": "Art and presentation"
},
{
"href": "art.html#sound",
"en": "Sound and music",
"zh": "音效與音樂",
"page": "Art and presentation"
},
{
"href": "art.html#files",
"en": "Files by key",
"zh": "檔案以 key 命名",
"page": "Art and presentation"
},
{
"href": "tools.html",
"en": "Tools and tests",
"zh": "工具與測試",
"page": "Tools and tests"
},
{
"href": "tools.html#editors",
"en": "Editors",
"zh": "編輯器",
"page": "Tools and tests"
},
{
"href": "tools.html#gen",
"en": "Data tools",
"zh": "資料工具",
"page": "Tools and tests"
},
{
"href": "tools.html#auto",
"en": "Auto-play and balance",
"zh": "自動遊玩與平衡",
"page": "Tools and tests"
},
{
"href": "tools.html#tests",
"en": "Tests",
"zh": "測試",
"page": "Tools and tests"
},
{
"href": "tools.html#wiki",
"en": "This wiki",
"zh": "這份 wiki",
"page": "Tools and tests"
},
{
"href": "monsters.html#m_slime",
"en": "Slime",
"zh": "史萊姆",
"page": "Monsters"
},
{
"href": "monsters.html#m_bat",
"en": "Shadow Bat",
"zh": "暗影蝙蝠",
"page": "Monsters"
},
{
"href": "monsters.html#m_golem",
"en": "Stone Golem",
"zh": "石巨人",
"page": "Monsters"
},
{
"href": "monsters.html#m_skeleton",
"en": "Skeleton Soldier",
"zh": "骷髏兵",
"page": "Monsters"
},
{
"href": "monsters.html#m_wraith",
"en": "Wraith",
"zh": "怨靈",
"page": "Monsters"
},
{
"href": "monsters.html#m_demon",
"en": "Imp",
"zh": "小惡魔",
"page": "Monsters"
},
{
"href": "monsters.html#m_demonlord_vorkath",
"en": "Vorkath",
"zh": "Vorkath 沃卡司",
"page": "Monsters"
},
{
"href": "monsters.html#m_vorkath_king",
"en": "Vorkath, the Sorcerer King",
"zh": "巫師王沃卡司",
"page": "Monsters"
},
{
"href": "monsters.html#m_mossling",
"en": "Mossling",
"zh": "苔蘚球",
"page": "Monsters"
},
{
"href": "monsters.html#m_loot_runner",
"en": "Loot Runner",
"zh": "搬寶小鬼",
"page": "Monsters"
},
{
"href": "monsters.html#m_treasure_imp",
"en": "Treasure Imp",
"zh": "寶箱小妖",
"page": "Monsters"
},
{
"href": "monsters.html#m_sprout_imp",
"en": "Sprout Imp",
"zh": "芽苗小鬼",
"page": "Monsters"
},
{
"href": "monsters.html#m_thorn_boar",
"en": "Thorn Boar",
"zh": "荊棘野豬",
"page": "Monsters"
},
{
"href": "monsters.html#m_forest_wolf",
"en": "Forest Wolf",
"zh": "森林狼",
"page": "Monsters"
},
{
"href": "monsters.html#m_horn_beetle",
"en": "Horn Beetle",
"zh": "角甲蟲",
"page": "Monsters"
},
{
"href": "monsters.html#m_toadstool",
"en": "Toadstool",
"zh": "毒蕈怪",
"page": "Monsters"
},
{
"href": "monsters.html#m_vine_snake",
"en": "Vine Snake",
"zh": "藤蔓蛇",
"page": "Monsters"
},
{
"href": "monsters.html#m_bear_cub",
"en": "Bear Cub",
"zh": "暴躁小熊",
"page": "Monsters"
},
{
"href": "monsters.html#m_pixie",
"en": "Trickster Pixie",
"zh": "惡作劇妖精",
"page": "Monsters"
},
{
"href": "monsters.html#m_bandit",
"en": "Forest Bandit",
"zh": "森林盜賊",
"page": "Monsters"
},
{
"href": "monsters.html#m_red_bat",
"en": "Red Cave Bat",
"zh": "赤洞蝙蝠",
"page": "Monsters"
},
{
"href": "monsters.html#m_rock_crab",
"en": "Rock Crab",
"zh": "岩殼蟹",
"page": "Monsters"
},
{
"href": "monsters.html#m_mole_miner",
"en": "Mole Miner",
"zh": "鼴鼠礦工",
"page": "Monsters"
},
{
"href": "monsters.html#m_crystal_spider",
"en": "Crystal Spider",
"zh": "水晶蜘蛛",
"page": "Monsters"
},
{
"href": "monsters.html#m_cave_troll",
"en": "Cave Troll",
"zh": "洞穴巨魔",
"page": "Monsters"
},
{
"href": "monsters.html#m_gem_slime",
"en": "Gem Slime",
"zh": "寶石史萊姆",
"page": "Monsters"
},
{
"href": "monsters.html#m_kobold",
"en": "Kobold Scout",
"zh": "狗頭人斥候",
"page": "Monsters"
},
{
"href": "monsters.html#m_stone_lizard",
"en": "Stone Lizard",
"zh": "石鱗蜥蜴",
"page": "Monsters"
},
{
"href": "monsters.html#m_glow_worm",
"en": "Glow Worm",
"zh": "螢光蠕蟲",
"page": "Monsters"
},
{
"href": "monsters.html#m_ore_golem",
"en": "Ore Golem",
"zh": "礦石魔像",
"page": "Monsters"
},
{
"href": "monsters.html#m_zombie",
"en": "Zombie",
"zh": "殭屍",
"page": "Monsters"
},
{
"href": "monsters.html#m_ghost_maiden",
"en": "Ghost Maiden",
"zh": "幽魂少女",
"page": "Monsters"
},
{
"href": "monsters.html#m_bone_archer",
"en": "Bone Archer",
"zh": "骸骨弓手",
"page": "Monsters"
},
{
"href": "monsters.html#m_mummy",
"en": "Mummy",
"zh": "木乃伊",
"page": "Monsters"
},
{
"href": "monsters.html#m_vampire_bat",
"en": "Vampire Bat",
"zh": "吸血蝙蝠",
"page": "Monsters"
},
{
"href": "monsters.html#m_ghoul",
"en": "Ghoul",
"zh": "食屍鬼",
"page": "Monsters"
},
{
"href": "monsters.html#m_lich",
"en": "Lich Apprentice",
"zh": "巫妖學徒",
"page": "Monsters"
},
{
"href": "monsters.html#m_skull_knight",
"en": "Skull Knight",
"zh": "骷髏騎士",
"page": "Monsters"
},
{
"href": "monsters.html#m_banshee",
"en": "Banshee",
"zh": "報喪女妖",
"page": "Monsters"
},
{
"href": "monsters.html#m_grave_rat",
"en": "Grave Rat",
"zh": "墓穴巨鼠",
"page": "Monsters"
},
{
"href": "monsters.html#m_salamander",
"en": "Fire Salamander",
"zh": "火蜥蜴",
"page": "Monsters"
},
{
"href": "monsters.html#m_magma_slime",
"en": "Magma Slime",
"zh": "熔岩史萊姆",
"page": "Monsters"
},
{
"href": "monsters.html#m_fire_imp",
"en": "Fire Imp",
"zh": "火焰小鬼",
"page": "Monsters"
},
{
"href": "monsters.html#m_ember_wolf",
"en": "Ember Wolf",
"zh": "餘燼狼",
"page": "Monsters"
},
{
"href": "monsters.html#m_flame_spirit",
"en": "Flame Spirit",
"zh": "火焰精靈",
"page": "Monsters"
},
{
"href": "monsters.html#m_lava_golem",
"en": "Lava Golem",
"zh": "熔岩魔像",
"page": "Monsters"
},
{
"href": "monsters.html#m_fire_drake",
"en": "Fire Drake",
"zh": "火焰飛龍",
"page": "Monsters"
},
{
"href": "monsters.html#m_ash_wraith",
"en": "Ash Wraith",
"zh": "灰燼怨靈",
"page": "Monsters"
},
{
"href": "monsters.html#m_phoenix_chick",
"en": "Phoenix Chick",
"zh": "雛鳳凰",
"page": "Monsters"
},
{
"href": "monsters.html#m_cinder_beetle",
"en": "Cinder Beetle",
"zh": "灰燼甲蟲",
"page": "Monsters"
},
{
"href": "monsters.html#m_ice_golem",
"en": "Ice Golem",
"zh": "冰魔像",
"page": "Monsters"
},
{
"href": "monsters.html#m_frost_wolf",
"en": "Frost Wolf",
"zh": "霜狼",
"page": "Monsters"
},
{
"href": "monsters.html#m_yeti",
"en": "Yeti",
"zh": "雪怪",
"page": "Monsters"
},
{
"href": "monsters.html#m_ice_slime",
"en": "Ice Slime",
"zh": "冰史萊姆",
"page": "Monsters"
},
{
"href": "monsters.html#m_frost_fairy",
"en": "Frost Fairy",
"zh": "霜之妖精",
"page": "Monsters"
},
{
"href": "monsters.html#m_penguin_knight",
"en": "Penguin Knight",
"zh": "企鵝騎士",
"page": "Monsters"
},
{
"href": "monsters.html#m_ice_wraith",
"en": "Ice Wraith",
"zh": "冰之怨靈",
"page": "Monsters"
},
{
"href": "monsters.html#m_mammoth",
"en": "Mammoth Calf",
"zh": "小長毛象",
"page": "Monsters"
},
{
"href": "monsters.html#m_crystal_serpent",
"en": "Crystal Serpent",
"zh": "冰晶巨蛇",
"page": "Monsters"
},
{
"href": "monsters.html#m_blizzard_owl",
"en": "Blizzard Owl",
"zh": "暴雪貓頭鷹",
"page": "Monsters"
},
{
"href": "monsters.html#m_dark_knight",
"en": "Dark Knight",
"zh": "黑暗騎士",
"page": "Monsters"
},
{
"href": "monsters.html#m_gargoyle",
"en": "Gargoyle",
"zh": "石像鬼",
"page": "Monsters"
},
{
"href": "monsters.html#m_demon_guard",
"en": "Demon Guard",
"zh": "惡魔守衛",
"page": "Monsters"
},
{
"href": "monsters.html#m_shadow_assassin",
"en": "Shadow Assassin",
"zh": "暗影刺客",
"page": "Monsters"
},
{
"href": "monsters.html#m_chimera",
"en": "Chimera",
"zh": "奇美拉",
"page": "Monsters"
},
{
"href": "monsters.html#m_minotaur",
"en": "Minotaur",
"zh": "牛頭人",
"page": "Monsters"
},
{
"href": "monsters.html#m_dark_mage",
"en": "Dark Mage",
"zh": "黑暗法師",
"page": "Monsters"
},
{
"href": "monsters.html#m_hellhound",
"en": "Hellhound",
"zh": "地獄犬",
"page": "Monsters"
},
{
"href": "monsters.html#m_armored_ogre",
"en": "Armored Ogre",
"zh": "鐵甲食人魔",
"page": "Monsters"
},
{
"href": "monsters.html#m_demon_general",
"en": "Demon General",
"zh": "惡魔將軍",
"page": "Monsters"
},
{
"href": "monsters.html#m_sproutle",
"en": "Sproutle",
"zh": "芽球",
"page": "Monsters"
},
{
"href": "monsters.html#m_mossbun",
"en": "Mossbun",
"zh": "苔兔",
"page": "Monsters"
},
{
"href": "monsters.html#m_thicketoad",
"en": "Thicketoad",
"zh": "苔蛙",
"page": "Monsters"
},
{
"href": "monsters.html#m_capling",
"en": "Capling",
"zh": "蘑菇仔",
"page": "Monsters"
},
{
"href": "monsters.html#m_buzzlet",
"en": "Buzzlet",
"zh": "嗡嗡蜂",
"page": "Monsters"
},
{
"href": "monsters.html#m_tartling",
"en": "Tartling",
"zh": "莓果塔塔",
"page": "Monsters"
},
{
"href": "monsters.html#m_bubbloon",
"en": "Bubbloon",
"zh": "泡泡水母",
"page": "Monsters"
},
{
"href": "monsters.html#m_mittenpip",
"en": "Mittenpip",
"zh": "圍巾企鵝",
"page": "Monsters"
},
{
"href": "monsters.html#m_bonekit",
"en": "Bonekit",
"zh": "骷髏貓",
"page": "Monsters"
},
{
"href": "monsters.html#m_geodillo",
"en": "Geodillo",
"zh": "晶甲犰狳",
"page": "Monsters"
},
{
"href": "monsters.html#m_stormlet",
"en": "Stormlet",
"zh": "雷雲羊",
"page": "Monsters"
},
{
"href": "monsters.html#m_tomebat",
"en": "Tomebat",
"zh": "書頁蝙蝠",
"page": "Monsters"
},
{
"href": "monsters.html#m_murkitten",
"en": "Murkitten",
"zh": "夜影貓",
"page": "Monsters"
},
{
"href": "monsters.html#m_hivebear",
"en": "Hivebear",
"zh": "蜂巢熊",
"page": "Monsters"
},
{
"href": "monsters.html#m_fungolem",
"en": "Fungolem",
"zh": "蕈菇巨像",
"page": "Monsters"
},
{
"href": "monsters.html#m_cragtortle",
"en": "Cragtortle",
"zh": "晶岩龜",
"page": "Monsters"
},
{
"href": "monsters.html#m_buried_colossus",
"en": "The Sleeping Colossus",
"zh": "沉睡的巨像",
"page": "Monsters"
},
{
"href": "monsters.html#m_grimoox",
"en": "Grimoox",
"zh": "魔典牛",
"page": "Monsters"
},
{
"href": "monsters.html#m_grimoox_warden",
"en": "Grimoire Warden",
"zh": "魔典守衛",
"page": "Monsters"
},
{
"href": "monsters.html#m_gravewarden",
"en": "Gravewarden",
"zh": "守墓骷髏騎士",
"page": "Monsters"
},
{
"href": "monsters.html#m_hollow_god",
"en": "The Hollow God",
"zh": "空洞之神",
"page": "Monsters"
},
{
"href": "monsters.html#m_hearthound",
"en": "Hearthound",
"zh": "爐火狐",
"page": "Monsters"
},
{
"href": "monsters.html#m_sphinxie",
"en": "Sphinxie",
"zh": "小斯芬克斯",
"page": "Monsters"
},
{
"href": "monsters.html#m_glacibear",
"en": "Glacibear",
"zh": "冰晶熊",
"page": "Monsters"
},
{
"href": "monsters.html#m_astrowl",
"en": "Astrowl",
"zh": "星辰梟法師",
"page": "Monsters"
},
{
"href": "monsters.html#m_sanctum_warden",
"en": "The Sanctum Warden",
"zh": "神殿守衛",
"page": "Monsters"
},
{
"href": "monsters.html#m_chronoknight",
"en": "Chronoknight",
"zh": "時計騎士",
"page": "Monsters"
},
{
"href": "monsters.html#m_grey_mask",
"en": "Grey Mask",
"zh": "灰面",
"page": "Monsters"
},
{
"href": "monsters.html#m_gearjaw",
"en": "Gearjaw Sentinel",
"zh": "齒顎哨兵",
"page": "Monsters"
},
{
"href": "monsters.html#m_thornveil",
"en": "Thornveil Knight",
"zh": "荊幕騎士",
"page": "Monsters"
},
{
"href": "monsters.html#m_hexwhisker",
"en": "Hexwhisker",
"zh": "咒鬚術士",
"page": "Monsters"
},
{
"href": "monsters.html#m_cragmaul",
"en": "Cragmaul",
"zh": "碎岩巨鬼",
"page": "Monsters"
},
{
"href": "monsters.html#m_hoardmaw",
"en": "Hoardmaw",
"zh": "貪寶獸",
"page": "Monsters"
},
{
"href": "monsters.html#m_slime_king",
"en": "The Slime King",
"zh": "史萊姆王",
"page": "Monsters"
},
{
"href": "monsters.html#m_bat_matron",
"en": "The Bat Matron",
"zh": "蝠群之母",
"page": "Monsters"
},
{
"href": "monsters.html#m_skeleton_scholar_boss",
"en": "The Skeleton Scholar",
"zh": "骸骨學者",
"page": "Monsters"
},
{
"href": "monsters.html#m_wraith_choir",
"en": "The Wraith Choir",
"zh": "怨靈詩班",
"page": "Monsters"
},
{
"href": "monsters.html#m_twin_golem",
"en": "The Twin Golem",
"zh": "雙生巨像",
"page": "Monsters"
},
{
"href": "monsters.html#m_traitor_captain",
"en": "The Traitor Captain",
"zh": "叛徒隊長",
"page": "Monsters"
},
{
"href": "monsters.html#m_bell_warden",
"en": "The Bell Warden",
"zh": "鐘樓守衛",
"page": "Monsters"
},
{
"href": "monsters.html#m_inner_qingxiao",
"en": "Qingxiao, the Inner Demon",
"zh": "心魔・青霄",
"page": "Monsters"
},
{
"href": "monsters.html#m_masked_cutpurse",
"en": "Masked Cutpurse",
"zh": "蒙面竊賊貓",
"page": "Monsters"
},
{
"href": "monsters.html#m_dune_seer",
"en": "Dune Seer",
"zh": "沙帷先知",
"page": "Monsters"
},
{
"href": "monsters.html#m_night_mirage",
"en": "Night Mirage",
"zh": "夜之幻影騎士",
"page": "Monsters"
},
{
"href": "monsters.html#m_tithemaw",
"en": "Tithemaw",
"zh": "千牙供奉獸",
"page": "Monsters"
},
{
"href": "monsters.html#m_rustjaw_warden",
"en": "Rustjaw Warden",
"zh": "鏽顎守門者",
"page": "Monsters"
},
{
"href": "monsters.html#m_usurper_maul",
"en": "Usurper Maul",
"zh": "篡位巨鎚王",
"page": "Monsters"
},
{
"href": "items.html#i_gem_atk",
"en": "Attack Gem",
"zh": "攻擊寶石",
"page": "Items"
},
{
"href": "items.html#i_gem_def",
"en": "Defense Gem",
"zh": "防禦寶石",
"page": "Items"
},
{
"href": "items.html#i_potion_red",
"en": "Red Health Potion",
"zh": "紅血瓶",
"page": "Items"
},
{
"href": "items.html#i_potion_blue",
"en": "Blue Health Potion",
"zh": "藍血瓶",
"page": "Items"
},
{
"href": "items.html#i_potion_mp",
"en": "Mana Potion",
"zh": "魔力藥水",
"page": "Items"
},
{
"href": "items.html#i_mana_spring",
"en": "Mana Spring",
"zh": "魔力泉",
"page": "Items"
},
{
"href": "items.html#i_exp_up",
"en": "Experience Crystal",
"zh": "經驗水晶",
"page": "Items"
},
{
"href": "items.html#i_scroll",
"en": "Scroll of Teleportation",
"zh": "傳送卷軸",
"page": "Items"
},
{
"href": "items.html#i_coin",
"en": "Gold Coin",
"zh": "金幣",
"page": "Items"
},
{
"href": "items.html#i_key_yellow",
"en": "Yellow Key",
"zh": "黃鑰匙",
"page": "Items"
},
{
"href": "items.html#i_key_blue",
"en": "Blue Key",
"zh": "藍鑰匙",
"page": "Items"
},
{
"href": "items.html#i_key_red",
"en": "Red Key",
"zh": "紅鑰匙",
"page": "Items"
},
{
"href": "items.html#i_potion_str",
"en": "Strength Potion",
"zh": "力量藥水",
"page": "Items"
},
{
"href": "items.html#i_potion_def",
"en": "Defense Potion",
"zh": "防禦藥水",
"page": "Items"
},
{
"href": "weapons.html#wand",
"en": "Apprentice's Wand",
"zh": "見習者法杖",
"page": "Weapons"
},
{
"href": "weapons.html#bow",
"en": "Hunter's Bow",
"zh": "獵人短弓",
"page": "Weapons"
},
{
"href": "weapons.html#long_bow",
"en": "Long Bow",
"zh": "長弓",
"page": "Weapons"
},
{
"href": "weapons.html#twin_daggers",
"en": "Twin Daggers",
"zh": "雙生短匕",
"page": "Weapons"
},
{
"href": "weapons.html#war_hammer",
"en": "War Hammer",
"zh": "戰爭巨鎚",
"page": "Weapons"
},
{
"href": "items.html#i_cloth_robe",
"en": "Cloth Robe",
"zh": "布衣長袍",
"page": "Items"
},
{
"href": "items.html#i_guardian_plate",
"en": "Guardian Plate",
"zh": "守護重甲",
"page": "Items"
},
{
"href": "items.html#i_swift_leather",
"en": "Swift Leather",
"zh": "疾風皮甲",
"page": "Items"
},
{
"href": "items.html#i_focus_talisman",
"en": "Focus Talisman",
"zh": "專注護符",
"page": "Items"
},
{
"href": "items.html#i_berserker_charm",
"en": "Berserker Charm",
"zh": "狂戰士護身符",
"page": "Items"
},
{
"href": "items.html#i_guardian_ring",
"en": "Ring of the Guardian",
"zh": "守護者之戒",
"page": "Items"
},
{
"href": "weapons.html#qingxiao_blade",
"en": "Qingxiao",
"zh": "青霄",
"page": "Weapons"
},
{
"href": "items.html#i_soul_echo_bell",
"en": "Soul Echo Bell",
"zh": "魂返鐘",
"page": "Items"
},
{
"href": "items.html#i_key_bellward",
"en": "Bell-carved Key",
"zh": "鐘紋鑰匙",
"page": "Items"
},
{
"href": "items.html#i_ancient_amulet",
"en": "Ancient Amulet",
"zh": "古代護身符",
"page": "Items"
},
{
"href": "items.html#i_silver_ring",
"en": "Silver Ring",
"zh": "銀戒指",
"page": "Items"
},
{
"href": "items.html#i_lost_crown",
"en": "Lost Crown",
"zh": "遺失的王冠",
"page": "Items"
},
{
"href": "items.html#i_healing_herb",
"en": "Healing Herb",
"zh": "治療草藥",
"page": "Items"
},
{
"href": "items.html#i_treasure_map",
"en": "Treasure Map",
"zh": "藏寶圖",
"page": "Items"
},
{
"href": "items.html#i_sealed_letter",
"en": "Sealed Letter",
"zh": "封印信件",
"page": "Items"
},
{
"href": "items.html#i_old_lantern",
"en": "Old Lantern",
"zh": "舊油燈",
"page": "Items"
},
{
"href": "items.html#i_spell_book",
"en": "Spell Book",
"zh": "魔法書",
"page": "Items"
},
{
"href": "items.html#i_golden_chalice",
"en": "Golden Chalice",
"zh": "黃金聖杯",
"page": "Items"
},
{
"href": "items.html#i_phoenix_feather",
"en": "Phoenix Feather",
"zh": "鳳凰羽毛",
"page": "Items"
},
{
"href": "items.html#i_broken_sword",
"en": "Broken Sword",
"zh": "斷劍",
"page": "Items"
},
{
"href": "items.html#i_magic_mirror",
"en": "Magic Mirror",
"zh": "魔鏡",
"page": "Items"
},
{
"href": "items.html#i_music_box",
"en": "Music Box",
"zh": "音樂盒",
"page": "Items"
},
{
"href": "items.html#i_crystal_ball",
"en": "Crystal Ball",
"zh": "水晶球",
"page": "Items"
},
{
"href": "items.html#i_dragon_egg",
"en": "Dragon Egg",
"zh": "龍蛋",
"page": "Items"
},
{
"href": "items.html#i_holy_water",
"en": "Holy Water",
"zh": "聖水",
"page": "Items"
},
{
"href": "items.html#i_rope",
"en": "Rope",
"zh": "繩索",
"page": "Items"
},
{
"href": "items.html#i_pickaxe",
"en": "Pickaxe",
"zh": "十字鎬",
"page": "Items"
},
{
"href": "items.html#i_fishing_rod",
"en": "Fishing Rod",
"zh": "釣竿",
"page": "Items"
},
{
"href": "items.html#i_lucky_clover",
"en": "Lucky Clover",
"zh": "幸運草",
"page": "Items"
},
{
"href": "items.html#i_silver_bell",
"en": "Silver Bell",
"zh": "銀鈴",
"page": "Items"
},
{
"href": "items.html#i_hourglass",
"en": "Hourglass",
"zh": "沙漏",
"page": "Items"
},
{
"href": "items.html#i_compass",
"en": "Compass",
"zh": "羅盤",
"page": "Items"
},
{
"href": "items.html#i_star_fragment",
"en": "Star Fragment",
"zh": "星之碎片",
"page": "Items"
},
{
"href": "items.html#i_moon_stone",
"en": "Moon Stone",
"zh": "月之石",
"page": "Items"
},
{
"href": "items.html#i_sun_medallion",
"en": "Sun Medallion",
"zh": "太陽徽章",
"page": "Items"
},
{
"href": "items.html#i_wooden_doll",
"en": "Wooden Doll",
"zh": "木偶",
"page": "Items"
},
{
"href": "items.html#i_family_portrait",
"en": "Family Portrait",
"zh": "全家福",
"page": "Items"
},
{
"href": "items.html#i_locket",
"en": "Locket",
"zh": "心型項鍊墜",
"page": "Items"
},
{
"href": "items.html#i_ancient_coin",
"en": "Ancient Coin",
"zh": "古代錢幣",
"page": "Items"
},
{
"href": "items.html#i_bone_flute",
"en": "Bone Flute",
"zh": "骨笛",
"page": "Items"
},
{
"href": "items.html#i_rune_stone",
"en": "Rune Stone",
"zh": "符文石",
"page": "Items"
},
{
"href": "items.html#i_candle",
"en": "Candle",
"zh": "蠟燭",
"page": "Items"
},
{
"href": "items.html#i_bread_loaf",
"en": "Bread Loaf",
"zh": "麵包",
"page": "Items"
},
{
"href": "items.html#i_red_apple",
"en": "Red Apple",
"zh": "紅蘋果",
"page": "Items"
},
{
"href": "items.html#i_cheese_wheel",
"en": "Cheese Wheel",
"zh": "起司",
"page": "Items"
},
{
"href": "items.html#i_wine_bottle",
"en": "Wine Bottle",
"zh": "葡萄酒",
"page": "Items"
},
{
"href": "items.html#i_flower_bouquet",
"en": "Flower Bouquet",
"zh": "花束",
"page": "Items"
},
{
"href": "items.html#i_bird_cage",
"en": "Bird Cage",
"zh": "鳥籠",
"page": "Items"
},
{
"href": "items.html#i_quill",
"en": "Quill and Ink",
"zh": "羽毛筆與墨水",
"page": "Items"
},
{
"href": "items.html#i_spectacles",
"en": "Spectacles",
"zh": "眼鏡",
"page": "Items"
},
{
"href": "items.html#i_pocket_watch",
"en": "Pocket Watch",
"zh": "懷錶",
"page": "Items"
},
{
"href": "items.html#i_emblem_shield",
"en": "Emblem Shield",
"zh": "紋章盾",
"page": "Items"
},
{
"href": "items.html#i_war_horn",
"en": "War Horn",
"zh": "戰號角",
"page": "Items"
},
{
"href": "items.html#i_prayer_beads",
"en": "Prayer Beads",
"zh": "念珠",
"page": "Items"
},
{
"href": "items.html#i_poison_vial",
"en": "Poison Vial",
"zh": "毒藥瓶",
"page": "Items"
},
{
"href": "items.html#i_antidote",
"en": "Antidote",
"zh": "解毒劑",
"page": "Items"
},
{
"href": "items.html#i_mushroom_basket",
"en": "Mushroom Basket",
"zh": "蘑菇籃",
"page": "Items"
},
{
"href": "items.html#i_crystal_shard",
"en": "Crystal Shard",
"zh": "水晶碎片",
"page": "Items"
},
{
"href": "items.html#i_old_key_ring",
"en": "Old Key Ring",
"zh": "舊鑰匙圈",
"page": "Items"
},
{
"href": "items.html#i_key_emerald",
"en": "Emerald Key",
"zh": "翡翠鑰匙",
"page": "Items"
},
{
"href": "items.html#i_key_amethyst",
"en": "Amethyst Key",
"zh": "紫水晶鑰匙",
"page": "Items"
},
{
"href": "items.html#i_key_vault",
"en": "Vault Key",
"zh": "寶庫鑰匙",
"page": "Items"
},
{
"href": "items.html#i_key_silver",
"en": "Silver Key",
"zh": "白銀鑰匙",
"page": "Items"
},
{
"href": "items.html#i_key_bronze",
"en": "Bronze Key",
"zh": "青銅鑰匙",
"page": "Items"
},
{
"href": "items.html#i_key_obsidian",
"en": "Obsidian Key",
"zh": "黑曜石鑰匙",
"page": "Items"
},
{
"href": "items.html#i_key_frost",
"en": "Frost Key",
"zh": "寒冰鑰匙",
"page": "Items"
},
{
"href": "items.html#i_key_flame",
"en": "Flame Key",
"zh": "烈焰鑰匙",
"page": "Items"
},
{
"href": "items.html#i_key_bone",
"en": "Bone Key",
"zh": "骸骨鑰匙",
"page": "Items"
},
{
"href": "items.html#i_key_rune",
"en": "Rune Key",
"zh": "符文鑰匙",
"page": "Items"
},
{
"href": "items.html#i_key_sun",
"en": "Sun Key",
"zh": "太陽鑰匙",
"page": "Items"
},
{
"href": "weapons.html#sword",
"en": "Iron Sword",
"zh": "鐵劍",
"page": "Weapons"
},
{
"href": "weapons.html#memory_blade",
"en": "Memory Blade",
"zh": "憶刃",
"page": "Weapons"
},
{
"href": "weapons.html#greatsword",
"en": "Greatsword",
"zh": "雙手大劍",
"page": "Weapons"
},
{
"href": "weapons.html#staff",
"en": "Oak Staff",
"zh": "橡木法杖",
"page": "Weapons"
},
{
"href": "items.html#i_key_cage",
"en": "Cage Key",
"zh": "鐵籠鑰匙",
"page": "Items"
},
{
"href": "items.html#i_key_orchard",
"en": "Orchard Key",
"zh": "舊果園的鑰匙",
"page": "Items"
},
{
"href": "items.html#i_key_cells",
"en": "Cell Keys",
"zh": "牢房的鑰匙",
"page": "Items"
},
{
"href": "items.html#i_chest_key_bronze",
"en": "Bronze Chest Key",
"zh": "銅寶箱鑰匙",
"page": "Items"
},
{
"href": "items.html#i_chest_key_iron",
"en": "Iron Chest Key",
"zh": "鐵寶箱鑰匙",
"page": "Items"
},
{
"href": "items.html#i_chest_key_silver",
"en": "Silver Chest Key",
"zh": "銀寶箱鑰匙",
"page": "Items"
},
{
"href": "items.html#i_chest_key_gold",
"en": "Gold Chest Key",
"zh": "金寶箱鑰匙",
"page": "Items"
},
{
"href": "items.html#i_chest_key_diamond",
"en": "Diamond Chest Key",
"zh": "鑽石寶箱鑰匙",
"page": "Items"
},
{
"href": "items.html#i_mat_bowstring",
"en": "Bowstring",
"zh": "弓弦",
"page": "Items"
},
{
"href": "items.html#i_mat_eagle_feather",
"en": "Eagle Feather",
"zh": "鷹羽",
"page": "Items"
},
{
"href": "items.html#i_mat_iron_ore",
"en": "Iron Ore",
"zh": "鐵礦石",
"page": "Items"
},
{
"href": "items.html#i_mat_steel_ingot",
"en": "Steel Ingot",
"zh": "精鋼錠",
"page": "Items"
},
{
"href": "items.html#i_mat_mana_shard",
"en": "Mana Shard",
"zh": "魔力碎片",
"page": "Items"
},
{
"href": "items.html#i_mat_star_dust",
"en": "Star Dust",
"zh": "星塵",
"page": "Items"
},
{
"href": "items.html#i_junk_bone",
"en": "Beast Bone",
"zh": "獸骨",
"page": "Items"
},
{
"href": "items.html#i_junk_slime_gel",
"en": "Slime Gel",
"zh": "史萊姆黏液",
"page": "Items"
},
{
"href": "items.html#i_junk_bat_wing",
"en": "Bat Wing",
"zh": "蝙蝠翼",
"page": "Items"
},
{
"href": "items.html#i_junk_rusty_coin",
"en": "Rusty Coin",
"zh": "生鏽銅幣",
"page": "Items"
},
{
"href": "items.html#i_mat_stolen_steel",
"en": "Stolen Blade Steel",
"zh": "被偷走的劍鋼",
"page": "Items"
},
{
"href": "items.html#i_mat_sunwood_core",
"en": "Sunwood Core",
"zh": "日木杖芯",
"page": "Items"
},
{
"href": "items.html#i_mat_echo_crystal",
"en": "Echo Crystal",
"zh": "回憶水晶",
"page": "Items"
},
{
"href": "items.html#i_mat_tithe_sinew",
"en": "Tithemaw Sinew",
"zh": "供奉獸之筋",
"page": "Items"
},
{
"href": "items.html#i_mat_warden_anvil",
"en": "Warden's Anvil-stone",
"zh": "守門者鐵砧石",
"page": "Items"
},
{
"href": "items.html#i_mat_giant_ingot",
"en": "Giant's Ingot",
"zh": "巨人鋼錠",
"page": "Items"
},
{
"href": "events.html#p_act01",
"en": "The Reflection in the Well (ev_village_well)",
"zh": "井中倒影（ev_village_well）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": "Words in the Smoke (ev_village_chimney)",
"zh": "灶煙裡的話（ev_village_chimney）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": "The New Grave (ev_village_grave_new)",
"zh": "新墳（ev_village_grave_new）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": "The Full Bowl (ev_village_dog_bowl)",
"zh": "滿滿的狗碗（ev_village_dog_bowl）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": "The Village Ledger (ev_village_ledger)",
"zh": "村裡的帳冊（ev_village_ledger）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": "The Bell Rope (ev_village_bell_rope)",
"zh": "鈴繩（ev_village_bell_rope）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": "Dust in the Chapel (ev_village_chapel_dust)",
"zh": "禮拜堂的灰（ev_village_chapel_dust）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": "Dad's Plough (ev_village_old_plough)",
"zh": "爸爸的犁（ev_village_old_plough）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": "The Cracked Bell (ev_bell_cracked)",
"zh": "裂開的鐘（ev_bell_cracked）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": "The Bell-ringer's Key (ev_bell_ringer_key)",
"zh": "敲鐘人的鑰匙（ev_bell_ringer_key）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": "The Bell-ringer's Room (ev_bell_ringer_room)",
"zh": "敲鐘人的小屋（ev_bell_ringer_room）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": "The Frayed Bell Rope (ev_bell_rope)",
"zh": "磨斷的鐘繩（ev_bell_rope）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": "The Lost Clapper (ev_bell_clapper)",
"zh": "失落的鐘舌（ev_bell_clapper）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": "The Bell Rings Again (ev_bell_rings)",
"zh": "鐘聲再響（ev_bell_rings）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": "The Road North (ev_elder_north_road)",
"zh": "北邊的路（ev_elder_north_road）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": "The Well at Night (ev_elder_well_night)",
"zh": "夜裡的井（ev_elder_well_night）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": "The Missing Ledger (ev_elder_ledger)",
"zh": "失蹤的帳本（ev_elder_ledger）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": "A Bell With No Sound (ev_elder_bell_rumour)",
"zh": "不會響的鐘（ev_elder_bell_rumour）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": "The Elder's Last Wish (ev_elder_last_wish)",
"zh": "村長最後的心願（ev_elder_last_wish）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": "Buy a Potion (ev_elder_potion)",
"zh": "向村長買藥（ev_elder_potion）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": "The Elder Trusts You (ev_elder_trusted)",
"zh": "村長信任你了（ev_elder_trusted）",
"page": "Events"
},
{
"href": "events.html#p_act01",
"en": " (ev_打到第一層Boss)",
"zh": "（ev_打到第一層Boss）",
"page": "Events"
},
{
"href": "events.html#p_act02",
"en": "The Broken Arrow (ev_forest_broken_arrow)",
"zh": "斷箭（ev_forest_broken_arrow）",
"page": "Events"
},
{
"href": "events.html#p_act02",
"en": "The Tampered Snare (ev_forest_snare)",
"zh": "被動過的陷阱（ev_forest_snare）",
"page": "Events"
},
{
"href": "events.html#p_act02",
"en": "The Old Master's Mark (ev_forest_old_wizard_mark)",
"zh": "老師父的記號（ev_forest_old_wizard_mark）",
"page": "Events"
},
{
"href": "events.html#p_act02",
"en": "The Collectors' Net (ev_forest_trap_net)",
"zh": "收集者的網（ev_forest_trap_net）",
"page": "Events"
},
{
"href": "events.html#p_act02",
"en": "The Hunter's Hollow (ev_forest_hunter_cache)",
"zh": "獵人的樹洞（ev_forest_hunter_cache）",
"page": "Events"
},
{
"href": "events.html#p_act02",
"en": "The Boundary Stone (ev_forest_stone_marker)",
"zh": "界石（ev_forest_stone_marker）",
"page": "Events"
},
{
"href": "events.html#p_act02",
"en": "The Child in the Mist (ev_forest_lost_child)",
"zh": "霧中的孩子（ev_forest_lost_child）",
"page": "Events"
},
{
"href": "events.html#p_act02",
"en": "The Charcoal Kiln (ev_forest_charcoal_kiln)",
"zh": "炭窯（ev_forest_charcoal_kiln）",
"page": "Events"
},
{
"href": "events.html#p_act03",
"en": "Words in the Breastplate (ev_gate_soldier_plate)",
"zh": "胸甲上的字（ev_gate_soldier_plate）",
"page": "Events"
},
{
"href": "events.html#p_act03",
"en": "The Seal Rubbing (ev_gate_seal_rubbing)",
"zh": "封印的拓本（ev_gate_seal_rubbing）",
"page": "Events"
},
{
"href": "events.html#p_act03",
"en": "The First Forge Fire (ev_gate_forge_first)",
"zh": "第一爐火（ev_gate_forge_first）",
"page": "Events"
},
{
"href": "events.html#p_act03",
"en": "The Broken Ram (ev_gate_broken_ram)",
"zh": "斷裂的攻城槌（ev_gate_broken_ram）",
"page": "Events"
},
{
"href": "events.html#p_act03",
"en": "The Quartermaster's Chest (ev_gate_quartermaster_cache)",
"zh": "軍需箱（ev_gate_quartermaster_cache）",
"page": "Events"
},
{
"href": "events.html#p_act03",
"en": "The Deserter's Pack (ev_gate_deserters_kit)",
"zh": "逃兵的背包（ev_gate_deserters_kit）",
"page": "Events"
},
{
"href": "events.html#p_act03",
"en": "The Old Banner (ev_gate_old_banner)",
"zh": "舊旗（ev_gate_old_banner）",
"page": "Events"
},
{
"href": "events.html#p_act03",
"en": "A Blade in the Slag (ev_gate_forge_slag)",
"zh": "爐渣裡的劍胚（ev_gate_forge_slag）",
"page": "Events"
},
{
"href": "events.html#p_act04",
"en": "The Torn Page (ev_library_torn_page)",
"zh": "The Torn Page（ev_library_torn_page）",
"page": "Events"
},
{
"href": "events.html#p_act04",
"en": "The Second Page (ev_library_torn_page_v2)",
"zh": "The Second Page（ev_library_torn_page_v2）",
"page": "Events"
},
{
"href": "events.html#p_act04",
"en": "The Fingerprint (ev_library_torn_page_v4)",
"zh": "The Fingerprint（ev_library_torn_page_v4）",
"page": "Events"
},
{
"href": "events.html#p_act04",
"en": "The Scholar's Whisper (ev_library_scholar_whisper)",
"zh": "The Scholar's Whisper（ev_library_scholar_whisper）",
"page": "Events"
},
{
"href": "events.html#p_act04",
"en": "Not Here (ev_library_scholar_whisper_v2)",
"zh": "Not Here（ev_library_scholar_whisper_v2）",
"page": "Events"
},
{
"href": "events.html#p_act04",
"en": "Don't Rush It (ev_library_scholar_whisper_v4)",
"zh": "Don't Rush It（ev_library_scholar_whisper_v4）",
"page": "Events"
},
{
"href": "events.html#p_act04",
"en": "The Falling Shelf (ev_library_shelf_collapse)",
"zh": "The Falling Shelf（ev_library_shelf_collapse）",
"page": "Events"
},
{
"href": "events.html#p_act04",
"en": "Knocked Over (ev_library_shelf_collapse_v3)",
"zh": "Knocked Over（ev_library_shelf_collapse_v3）",
"page": "Events"
},
{
"href": "events.html#p_act05",
"en": "The Ten-Year Candle (ev_crypt_ten_year_candle)",
"zh": "The Ten-Year Candle（ev_crypt_ten_year_candle）",
"page": "Events"
},
{
"href": "events.html#p_act05",
"en": "The Snuffed Candle (ev_crypt_ten_year_candle_v4)",
"zh": "The Snuffed Candle（ev_crypt_ten_year_candle_v4）",
"page": "Events"
},
{
"href": "events.html#p_act05",
"en": "The Nameless Brick (ev_crypt_nameless_brick)",
"zh": "The Nameless Brick（ev_crypt_nameless_brick）",
"page": "Events"
},
{
"href": "events.html#p_act05",
"en": "Another Blank Brick (ev_crypt_nameless_brick_v2)",
"zh": "Another Blank Brick（ev_crypt_nameless_brick_v2）",
"page": "Events"
},
{
"href": "events.html#p_act05",
"en": "The Brick That Counts (ev_crypt_nameless_brick_v4)",
"zh": "The Brick That Counts（ev_crypt_nameless_brick_v4）",
"page": "Events"
},
{
"href": "events.html#p_act05",
"en": "The Choir's Echo (ev_crypt_choir_echo)",
"zh": "The Choir's Echo（ev_crypt_choir_echo）",
"page": "Events"
},
{
"href": "events.html#p_act05",
"en": "The Missing Voice (ev_crypt_choir_echo_v2)",
"zh": "The Missing Voice（ev_crypt_choir_echo_v2）",
"page": "Events"
},
{
"href": "events.html#p_act05",
"en": "The Lullaby (ev_crypt_choir_echo_v3)",
"zh": "The Lullaby（ev_crypt_choir_echo_v3）",
"page": "Events"
},
{
"href": "events.html#p_act05",
"en": "The Choir Calls You (ev_crypt_choir_echo_v4)",
"zh": "The Choir Calls You（ev_crypt_choir_echo_v4）",
"page": "Events"
},
{
"href": "events.html#p_act06",
"en": "The Twin Crystal (ev_cavern_twin_crystal)",
"zh": "The Twin Crystal（ev_cavern_twin_crystal）",
"page": "Events"
},
{
"href": "events.html#p_act06",
"en": "The Cracked Twin (ev_cavern_twin_crystal_v3)",
"zh": "The Cracked Twin（ev_cavern_twin_crystal_v3）",
"page": "Events"
},
{
"href": "events.html#p_act06",
"en": "Crystal Reflection (ev_cavern_twin_crystal_v4)",
"zh": "Crystal Reflection（ev_cavern_twin_crystal_v4）",
"page": "Events"
},
{
"href": "events.html#p_act06",
"en": "The Echo Wall (ev_cavern_echo_wall)",
"zh": "The Echo Wall（ev_cavern_echo_wall）",
"page": "Events"
},
{
"href": "events.html#p_act06",
"en": "The Echo Asks (ev_cavern_echo_wall_v2)",
"zh": "The Echo Asks（ev_cavern_echo_wall_v2）",
"page": "Events"
},
{
"href": "events.html#p_act06",
"en": "The Echo Lies (ev_cavern_echo_wall_v4)",
"zh": "The Echo Lies（ev_cavern_echo_wall_v4）",
"page": "Events"
},
{
"href": "events.html#p_act06",
"en": "The Miner's Cache (ev_cavern_miner_cache)",
"zh": "The Miner's Cache（ev_cavern_miner_cache）",
"page": "Events"
},
{
"href": "events.html#p_act06",
"en": "Lamp Oil (ev_cavern_miner_cache_v2)",
"zh": "Lamp Oil（ev_cavern_miner_cache_v2）",
"page": "Events"
},
{
"href": "events.html#p_act06",
"en": "The Pick Marks (ev_cavern_miner_cache_v3)",
"zh": "The Pick Marks（ev_cavern_miner_cache_v3）",
"page": "Events"
},
{
"href": "events.html#p_act06",
"en": "The Last Shift (ev_cavern_miner_cache_v4)",
"zh": "The Last Shift（ev_cavern_miner_cache_v4）",
"page": "Events"
},
{
"href": "events.html#p_act07",
"en": "Smoke in the Barracks (ev_barracks_night_fire_v2)",
"zh": "Smoke in the Barracks（ev_barracks_night_fire_v2）",
"page": "Events"
},
{
"href": "events.html#p_act07",
"en": "Two at a Time (ev_barracks_night_fire_v4)",
"zh": "Two at a Time（ev_barracks_night_fire_v4）",
"page": "Events"
},
{
"href": "events.html#p_act07",
"en": "The Third Forge (ev_barracks_forge_t3)",
"zh": "The Third Forge（ev_barracks_forge_t3）",
"page": "Events"
},
{
"href": "events.html#p_act07",
"en": "The Quenching Trough (ev_barracks_forge_t3_v3)",
"zh": "The Quenching Trough（ev_barracks_forge_t3_v3）",
"page": "Events"
},
{
"href": "events.html#p_act07",
"en": "The Armourer's Chest (ev_barracks_forge_t3_v4)",
"zh": "The Armourer's Chest（ev_barracks_forge_t3_v4）",
"page": "Events"
},
{
"href": "events.html#p_act07",
"en": "The Deserter (ev_barracks_deserter)",
"zh": "The Deserter（ev_barracks_deserter）",
"page": "Events"
},
{
"href": "events.html#p_act07",
"en": "The Deserter's Price (ev_barracks_deserter_v2)",
"zh": "The Deserter's Price（ev_barracks_deserter_v2）",
"page": "Events"
},
{
"href": "events.html#p_act07",
"en": "The Captain's Goods (ev_barracks_deserter_v4)",
"zh": "The Captain's Goods（ev_barracks_deserter_v4）",
"page": "Events"
},
{
"href": "events.html#p_act08",
"en": "The Seventh Bell (ev_sanctum_seventh_bell)",
"zh": "The Seventh Bell（ev_sanctum_seventh_bell）",
"page": "Events"
},
{
"href": "events.html#p_act08",
"en": "The Bell's Clapper (ev_sanctum_seventh_bell_v3)",
"zh": "The Bell's Clapper（ev_sanctum_seventh_bell_v3）",
"page": "Events"
},
{
"href": "events.html#p_act08",
"en": "The Bell Rope (ev_sanctum_seventh_bell_v4)",
"zh": "The Bell Rope（ev_sanctum_seventh_bell_v4）",
"page": "Events"
},
{
"href": "events.html#p_act08",
"en": "The Warden's Oath (ev_sanctum_warden_oath_v2)",
"zh": "The Warden's Oath（ev_sanctum_warden_oath_v2）",
"page": "Events"
},
{
"href": "events.html#p_act08",
"en": "The Oath Broken (ev_sanctum_warden_oath_v3)",
"zh": "The Oath Broken（ev_sanctum_warden_oath_v3）",
"page": "Events"
},
{
"href": "events.html#p_act08",
"en": "The Oath Passed On (ev_sanctum_warden_oath_v4)",
"zh": "The Oath Passed On（ev_sanctum_warden_oath_v4）",
"page": "Events"
},
{
"href": "events.html#p_act08",
"en": "Prayer in the Crack (ev_sanctum_crack_prayer_v2)",
"zh": "Prayer in the Crack（ev_sanctum_crack_prayer_v2）",
"page": "Events"
},
{
"href": "events.html#p_act08",
"en": "The Answered Prayer (ev_sanctum_crack_prayer_v4)",
"zh": "The Answered Prayer（ev_sanctum_crack_prayer_v4）",
"page": "Events"
},
{
"href": "events.html#p_act09",
"en": "The Mirror (ev_antechamber_mirror_self)",
"zh": "The Mirror（ev_antechamber_mirror_self）",
"page": "Events"
},
{
"href": "events.html#p_act09",
"en": "The Smiling Reflection (ev_antechamber_mirror_self_v2)",
"zh": "The Smiling Reflection（ev_antechamber_mirror_self_v2）",
"page": "Events"
},
{
"href": "events.html#p_act09",
"en": "The Reflection Speaks (ev_antechamber_mirror_self_v3)",
"zh": "The Reflection Speaks（ev_antechamber_mirror_self_v3）",
"page": "Events"
},
{
"href": "events.html#p_act09",
"en": "The Empty Mirror (ev_antechamber_mirror_self_v4)",
"zh": "The Empty Mirror（ev_antechamber_mirror_self_v4）",
"page": "Events"
},
{
"href": "events.html#p_act09",
"en": "The Old Sword Rack (ev_antechamber_old_sword_rack)",
"zh": "The Old Sword Rack（ev_antechamber_old_sword_rack）",
"page": "Events"
},
{
"href": "events.html#p_act09",
"en": "The Teacher's Sword (ev_antechamber_old_sword_rack_v2)",
"zh": "The Teacher's Sword（ev_antechamber_old_sword_rack_v2）",
"page": "Events"
},
{
"href": "events.html#p_act09",
"en": "The Empty Slot (ev_antechamber_old_sword_rack_v3)",
"zh": "The Empty Slot（ev_antechamber_old_sword_rack_v3）",
"page": "Events"
},
{
"href": "events.html#p_act09",
"en": "Liora's Voice (ev_antechamber_liora_voice)",
"zh": "Liora's Voice（ev_antechamber_liora_voice）",
"page": "Events"
},
{
"href": "events.html#p_act09",
"en": "Liora Remembers (ev_antechamber_liora_voice_v2)",
"zh": "Liora Remembers（ev_antechamber_liora_voice_v2）",
"page": "Events"
},
{
"href": "events.html#p_act09",
"en": "Liora's Warning (ev_antechamber_liora_voice_v3)",
"zh": "Liora's Warning（ev_antechamber_liora_voice_v3）",
"page": "Events"
},
{
"href": "events.html#p_act10",
"en": "The Bone Field (ev_peak_bone_field)",
"zh": "The Bone Field（ev_peak_bone_field）",
"page": "Events"
},
{
"href": "events.html#p_act10",
"en": "The Bone with a Name (ev_peak_bone_field_v2)",
"zh": "The Bone with a Name（ev_peak_bone_field_v2）",
"page": "Events"
},
{
"href": "events.html#p_act10",
"en": "The Bone Ring (ev_peak_bone_field_v3)",
"zh": "The Bone Ring（ev_peak_bone_field_v3）",
"page": "Events"
},
{
"href": "events.html#p_act10",
"en": "The Fresh Bones (ev_peak_bone_field_v4)",
"zh": "The Fresh Bones（ev_peak_bone_field_v4）",
"page": "Events"
},
{
"href": "events.html#p_act10",
"en": "The Star Crack (ev_peak_star_crack)",
"zh": "The Star Crack（ev_peak_star_crack）",
"page": "Events"
},
{
"href": "events.html#p_act10",
"en": "The Star Speaks (ev_peak_star_crack_v3)",
"zh": "The Star Speaks（ev_peak_star_crack_v3）",
"page": "Events"
},
{
"href": "events.html#p_act10",
"en": "The Crack Widens (ev_peak_star_crack_v4)",
"zh": "The Crack Widens（ev_peak_star_crack_v4）",
"page": "Events"
},
{
"href": "events.html#p_act10",
"en": "Wushang's Memory (ev_peak_wushang_memory)",
"zh": "Wushang's Memory（ev_peak_wushang_memory）",
"page": "Events"
},
{
"href": "events.html#p_act10",
"en": "Wushang's Choice (ev_peak_wushang_memory_v2)",
"zh": "Wushang's Choice（ev_peak_wushang_memory_v2）",
"page": "Events"
},
{
"href": "events.html#p_act10",
"en": "Wushang's Wound (ev_peak_wushang_memory_v3)",
"zh": "Wushang's Wound（ev_peak_wushang_memory_v3）",
"page": "Events"
},
{
"href": "events.html#p_act10",
"en": "Wushang's Last Word (ev_peak_wushang_memory_v4)",
"zh": "Wushang's Last Word（ev_peak_wushang_memory_v4）",
"page": "Events"
},
{
"href": "events.html#p_ch01",
"en": "Mom's Hairpin (ev_c1_hairpin)",
"zh": "媽媽的髮簪（ev_c1_hairpin）",
"page": "Events"
},
{
"href": "events.html#p_ch01",
"en": "The Blacksmith Taken (ev_c1_smith_news)",
"zh": "鐵匠被抓走了（ev_c1_smith_news）",
"page": "Events"
},
{
"href": "events.html#p_ch01",
"en": "The Collectors' Order (ev_c1_collector_order)",
"zh": "收集者的命令（ev_c1_collector_order）",
"page": "Events"
},
{
"href": "events.html#p_ch01",
"en": "Sir Wobbles (ev_c1_sir_wobbles)",
"zh": "晃晃爵士（ev_c1_sir_wobbles）",
"page": "Events"
},
{
"href": "events.html#p_ch01",
"en": "The Baker, Tied Up (ev_c1_rescue_baker)",
"zh": "被綁的麵包師（ev_c1_rescue_baker）",
"page": "Events"
},
{
"href": "events.html#p_ch01",
"en": "The Shepherd Girl's Key (ev_c1_shepherd_key)",
"zh": "牧羊女的鑰匙（ev_c1_shepherd_key）",
"page": "Events"
},
{
"href": "events.html#p_ch01",
"en": "The Whetstone (ev_c1_whetstone)",
"zh": "磨刀石（ev_c1_whetstone）",
"page": "Events"
},
{
"href": "events.html#p_ch01",
"en": "The Hungry Soldier (ev_c1_hungry_soldier)",
"zh": "飢餓的士兵（ev_c1_hungry_soldier）",
"page": "Events"
},
{
"href": "events.html#p_ch01",
"en": "The Healer in the Orchard (ev_c1_rescue_healer)",
"zh": "舊果園的治療師（ev_c1_rescue_healer）",
"page": "Events"
},
{
"href": "events.html#p_ch01",
"en": "Grey Mask on the Stairs (ev_c1_greymask)",
"zh": "樓梯上的灰面（ev_c1_greymask）",
"page": "Events"
},
{
"href": "events.html#p_ch02",
"en": "Mom's Scarf (ev_c2_scarf)",
"zh": "媽媽的圍巾（ev_c2_scarf）",
"page": "Events"
},
{
"href": "events.html#p_ch02",
"en": "The Toasted Knight (ev_c2_wobbles)",
"zh": "被烤的爵士（ev_c2_wobbles）",
"page": "Events"
},
{
"href": "events.html#p_ch02",
"en": "Kai in the Snare (ev_c2_kai_snare)",
"zh": "捕獸夾裡的凱（ev_c2_kai_snare）",
"page": "Events"
},
{
"href": "events.html#p_ch02",
"en": "L's Letter (ev_c2_liora_letter)",
"zh": "L 的信（ev_c2_liora_letter）",
"page": "Events"
},
{
"href": "events.html#p_ch03",
"en": "Ledger, Page One (ev_c3_page1)",
"zh": "名冊第一頁（ev_c3_page1）",
"page": "Events"
},
{
"href": "events.html#p_ch03",
"en": "Ledger, Page Two (ev_c3_page2)",
"zh": "名冊第二頁（ev_c3_page2）",
"page": "Events"
},
{
"href": "events.html#p_ch03",
"en": "The 99% Map (ev_c3_pip_map)",
"zh": "百分之九十九的地圖（ev_c3_pip_map）",
"page": "Events"
},
{
"href": "events.html#p_ch03",
"en": "The Clerk Who Wrote the Names (ev_c3_clerk)",
"zh": "寫名字的書記（ev_c3_clerk）",
"page": "Events"
},
{
"href": "events.html#p_ch03",
"en": "The Talking Book (ev_c3_riddle)",
"zh": "會說話的書（ev_c3_riddle）",
"page": "Events"
},
{
"href": "events.html#p_ch03",
"en": "The Whole Ledger (ev_c3_ledger_whole)",
"zh": "完整的名冊（ev_c3_ledger_whole）",
"page": "Events"
},
{
"href": "events.html#p_ch03",
"en": "L's Second Letter (ev_c3_letter2)",
"zh": "L 的第二封信（ev_c3_letter2）",
"page": "Events"
},
{
"href": "events.html#p_ch04",
"en": "The Voice in the Wall (ev_c4_whisper)",
"zh": "牆裡的聲音（ev_c4_whisper）",
"page": "Events"
},
{
"href": "events.html#p_ch04",
"en": "The Slime King in Chains (ev_c4_slime_king)",
"zh": "被綁的史萊姆王（ev_c4_slime_king）",
"page": "Events"
},
{
"href": "events.html#p_ch04",
"en": "The Stone Wyrm (ev_c4_wyrm)",
"zh": "石龍（ev_c4_wyrm）",
"page": "Events"
},
{
"href": "events.html#p_ch04",
"en": "A Snowy Night, Twelve Years Ago (ev_c4_vision)",
"zh": "十二年前的雪夜（ev_c4_vision）",
"page": "Events"
},
{
"href": "events.html#p_ch04",
"en": "The Mural (ev_c4_mural)",
"zh": "壁畫（ev_c4_mural）",
"page": "Events"
},
{
"href": "events.html#p_ch05",
"en": "The Ambush at the Gate (ev_c5_ambush)",
"zh": "大門的埋伏（ev_c5_ambush）",
"page": "Events"
},
{
"href": "events.html#p_ch05",
"en": "A Barely Worn Uniform (ev_c5_pip_uniform)",
"zh": "九成新的制服（ev_c5_pip_uniform）",
"page": "Events"
},
{
"href": "events.html#p_ch05",
"en": "The Sleeping Guard (ev_c5_guard_key)",
"zh": "打瞌睡的衛兵（ev_c5_guard_key）",
"page": "Events"
},
{
"href": "events.html#p_ch05",
"en": "The Villagers in the Cells (ev_c5_cells)",
"zh": "牢房裡的村民（ev_c5_cells）",
"page": "Events"
},
{
"href": "events.html#p_ch05",
"en": "Mira (ev_c5_mira)",
"zh": "米菈（ev_c5_mira）",
"page": "Events"
},
{
"href": "events.html#p_ch05",
"en": "The Collectors' Captain (ev_c5_captain)",
"zh": "收集者的隊長（ev_c5_captain）",
"page": "Events"
},
{
"href": "events.html#p_ch05",
"en": "The Wooden Horse (ev_c5_horse)",
"zh": "小木馬（ev_c5_horse）",
"page": "Events"
},
{
"href": "events.html#p_ch05",
"en": "Beneath the Mask (ev_c5_unmask)",
"zh": "面具底下（ev_c5_unmask）",
"page": "Events"
},
{
"href": "events.html#p_ch06",
"en": "The Girl in the Mirror (ev_c6_mirror_voice)",
"zh": "鏡子裡的女孩（ev_c6_mirror_voice）",
"page": "Events"
},
{
"href": "events.html#p_ch06",
"en": "The Second Shard (ev_c6_shard2)",
"zh": "第二片碎鏡（ev_c6_shard2）",
"page": "Events"
},
{
"href": "events.html#p_ch06",
"en": "The Last Shard (ev_c6_shard3)",
"zh": "最後一片碎鏡（ev_c6_shard3）",
"page": "Events"
},
{
"href": "events.html#p_ch06",
"en": "The Whole Mirror (ev_c6_mirror_whole)",
"zh": "完整的鏡子（ev_c6_mirror_whole）",
"page": "Events"
},
{
"href": "events.html#p_ch06",
"en": "Sanctum Holy Water (ev_c6_pip_holywater)",
"zh": "神殿聖水（ev_c6_pip_holywater）",
"page": "Events"
},
{
"href": "events.html#p_ch06",
"en": "The Crystal Cradles (ev_c6_cradles)",
"zh": "水晶搖籃（ev_c6_cradles）",
"page": "Events"
},
{
"href": "events.html#p_ch06",
"en": "The Old Voice (ev_c6_god_voice)",
"zh": "古老的聲音（ev_c6_god_voice）",
"page": "Events"
},
{
"href": "events.html#p_ch06",
"en": "Mom and Dad (ev_c6_family)",
"zh": "爹娘（ev_c6_family）",
"page": "Events"
},
{
"href": "events.html#p_ch07",
"en": "Kai Holds the Door (ev_c7_kai)",
"zh": "凱守住大門（ev_c7_kai）",
"page": "Events"
},
{
"href": "events.html#p_ch07",
"en": "Pip's Dividend (ev_c7_pip_final)",
"zh": "皮普的分紅（ev_c7_pip_final）",
"page": "Events"
},
{
"href": "events.html#p_ch07",
"en": "Liora Behind the Door (ev_c7_liora_door)",
"zh": "門後的莉歐拉（ev_c7_liora_door）",
"page": "Events"
},
{
"href": "events.html#p_ch07",
"en": "Vorkath's Truth (ev_c7_vorkath)",
"zh": "沃卡司的真相（ev_c7_vorkath）",
"page": "Events"
},
{
"href": "events.html#p_ch07",
"en": "The Last Temptation (ev_c7_temptation)",
"zh": "最後的誘惑（ev_c7_temptation）",
"page": "Events"
},
{
"href": "events.html#p_ch07",
"en": "The Star of Peace (ev_c7_star)",
"zh": "安穩之星（ev_c7_star）",
"page": "Events"
},
{
"href": "events.html#p_chests",
"en": "A Chest Appears (Level5MonsterBossDiedEvent)",
"zh": "寶箱出現（Level5MonsterBossDiedEvent）",
"page": "Events"
},
{
"href": "events.html#p_chests",
"en": "A Chest Appears (Level10MonsterBossDiedEvent)",
"zh": "寶箱出現（Level10MonsterBossDiedEvent）",
"page": "Events"
},
{
"href": "events.html#p_chests",
"en": "A Chest Appears (Level15MonsterBossDiedEvent)",
"zh": "寶箱出現（Level15MonsterBossDiedEvent）",
"page": "Events"
},
{
"href": "events.html#p_chests",
"en": "A Chest Appears (Level20MonsterBossDiedEvent)",
"zh": "寶箱出現（Level20MonsterBossDiedEvent）",
"page": "Events"
},
{
"href": "events.html#p_chests",
"en": "A Chest Appears (Level25MonsterBossDiedEvent)",
"zh": "寶箱出現（Level25MonsterBossDiedEvent）",
"page": "Events"
},
{
"href": "events.html#p_chests",
"en": "A Chest Appears (Level30MonsterBossDiedEvent)",
"zh": "寶箱出現（Level30MonsterBossDiedEvent）",
"page": "Events"
},
{
"href": "events.html#p_chests",
"en": "A Chest Appears (Level35MonsterBossDiedEvent)",
"zh": "寶箱出現（Level35MonsterBossDiedEvent）",
"page": "Events"
},
{
"href": "events.html#p_chests",
"en": "A Chest Appears (Level40MonsterBossDiedEvent)",
"zh": "寶箱出現（Level40MonsterBossDiedEvent）",
"page": "Events"
},
{
"href": "events.html#p_chests",
"en": "A Chest Appears (Level45MonsterBossDiedEvent)",
"zh": "寶箱出現（Level45MonsterBossDiedEvent）",
"page": "Events"
},
{
"href": "events.html#p_chests",
"en": "A Chest Appears (Level50MonsterBossDiedEvent)",
"zh": "寶箱出現（Level50MonsterBossDiedEvent）",
"page": "Events"
},
{
"href": "events.html#p_chests",
"en": "A Chest Appears (Level55MonsterBossDiedEvent)",
"zh": "寶箱出現（Level55MonsterBossDiedEvent）",
"page": "Events"
},
{
"href": "events.html#p_chests",
"en": "A Chest Appears (Level60MonsterBossDiedEvent)",
"zh": "寶箱出現（Level60MonsterBossDiedEvent）",
"page": "Events"
},
{
"href": "events.html#p_chests",
"en": "A Chest Appears (Level65MonsterBossDiedEvent)",
"zh": "寶箱出現（Level65MonsterBossDiedEvent）",
"page": "Events"
},
{
"href": "events.html#p_chests",
"en": "A Chest Appears (Level70MonsterBossDiedEvent)",
"zh": "寶箱出現（Level70MonsterBossDiedEvent）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "Sword Marks by the Road (ev_common_relic_road)",
"zh": "路邊的劍痕（ev_common_relic_road）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "Whispers on the Old Road (ev_common_whisper_old_road)",
"zh": "舊路上的耳語（ev_common_whisper_old_road）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "Supplies in the Wall (ev_common_cache_wall)",
"zh": "牆縫裡的補給（ev_common_cache_wall）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "Falling Rubble (ev_common_trap_rubble)",
"zh": "落石（ev_common_trap_rubble）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "The Soldier Under the Beam (ev_common_rescue_lost_soldier)",
"zh": "壓在梁下的士兵（ev_common_rescue_lost_soldier）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "The Merchant in the Ash (ev_common_merchant_echo_ash)",
"zh": "灰中的商人（ev_common_merchant_echo_ash）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "A Wandering Memory Shard (ev_common_shard_wandering)",
"zh": "飄蕩的記憶碎片（ev_common_shard_wandering）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "The Chipped Blade (ev_common_relic_chipped_blade)",
"zh": "缺口的劍（ev_common_relic_chipped_blade）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "An Old Song (ev_common_whisper_old_song)",
"zh": "舊曲（ev_common_whisper_old_song）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "A Coin in the Rat Nest (ev_common_cache_rat_nest)",
"zh": "鼠窩裡的金幣（ev_common_cache_rat_nest）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "Cart Ruts in Stone (ev_common_relic_road_v2)",
"zh": "Cart Ruts in Stone（ev_common_relic_road_v2）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "The Worn Seal (ev_common_relic_road_v3)",
"zh": "磨平的印章（ev_common_relic_road_v3）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "The Defaced Milestone (ev_common_relic_road_v4)",
"zh": "被鑿掉的路碑（ev_common_relic_road_v4）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "The Dry Stone Lantern (ev_common_relic_road_v5)",
"zh": "乾涸的石燈（ev_common_relic_road_v5）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "Footsteps Ahead (ev_common_whisper_old_road_v2)",
"zh": "Footsteps Ahead（ev_common_whisper_old_road_v2）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "The Road Remembers (ev_common_whisper_old_road_v3)",
"zh": "The Road Remembers（ev_common_whisper_old_road_v3）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "A Warning Unfinished (ev_common_whisper_old_road_v4)",
"zh": "A Warning Unfinished（ev_common_whisper_old_road_v4）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "Those Who Wait Above (ev_common_whisper_old_road_v5)",
"zh": "Those Who Wait Above（ev_common_whisper_old_road_v5）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "The Hollow Brick (ev_common_cache_wall_v2)",
"zh": "空心的磚（ev_common_cache_wall_v2）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "The Oilpaper Parcel (ev_common_cache_wall_v3)",
"zh": "油紙包（ev_common_cache_wall_v3）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "The Marked Nail (ev_common_cache_wall_v4)",
"zh": "有記號的銅釘（ev_common_cache_wall_v4）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "Fresh Dust (ev_common_cache_wall_v5)",
"zh": "新的灰（ev_common_cache_wall_v5）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "Pulled Supports (ev_common_trap_rubble_v2)",
"zh": "被抽走的木樁（ev_common_trap_rubble_v2）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "Loose Ceiling (ev_common_trap_rubble_v3)",
"zh": "Loose Ceiling（ev_common_trap_rubble_v3）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "The Widening Crack (ev_common_trap_rubble_v4)",
"zh": "The Widening Crack（ev_common_trap_rubble_v4）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "Tripwire in the Dust (ev_common_trap_rubble_v5)",
"zh": "Tripwire in the Dust（ev_common_trap_rubble_v5）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "The Soldier Without a Squad (ev_common_rescue_lost_soldier_v2)",
"zh": "The Soldier Without a Squad（ev_common_rescue_lost_soldier_v2）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "Whose Side? (ev_common_rescue_lost_soldier_v3)",
"zh": "Whose Side?（ev_common_rescue_lost_soldier_v3）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "Relief at the Wall (ev_common_rescue_lost_soldier_v4)",
"zh": "Relief at the Wall（ev_common_rescue_lost_soldier_v4）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "The Last Ration (ev_common_rescue_lost_soldier_v5)",
"zh": "The Last Ration（ev_common_rescue_lost_soldier_v5）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "One More Ware (ev_common_merchant_echo_ash_v2)",
"zh": "One More Ware（ev_common_merchant_echo_ash_v2）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "Prices in Ash (ev_common_merchant_echo_ash_v3)",
"zh": "Prices in Ash（ev_common_merchant_echo_ash_v3）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "The Haggling Echo (ev_common_merchant_echo_ash_v4)",
"zh": "The Haggling Echo（ev_common_merchant_echo_ash_v4）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "Empty Crates (ev_common_merchant_echo_ash_v5)",
"zh": "Empty Crates（ev_common_merchant_echo_ash_v5）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "The Unclaimed Shard (ev_common_shard_wandering_v2)",
"zh": "The Unclaimed Shard（ev_common_shard_wandering_v2）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "The Low Shard (ev_common_shard_wandering_v3)",
"zh": "The Low Shard（ev_common_shard_wandering_v3）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "A Borrowed Memory (ev_common_shard_wandering_v4)",
"zh": "A Borrowed Memory（ev_common_shard_wandering_v4）",
"page": "Events"
},
{
"href": "events.html#p_common",
"en": "The Fading Shard (ev_common_shard_wandering_v5)",
"zh": "The Fading Shard（ev_common_shard_wandering_v5）",
"page": "Events"
},
{
"href": "events.html#p_dungeon",
"en": "A Blood Altar (ev_d_altar)",
"zh": "血之祭壇（ev_d_altar）",
"page": "Events"
},
{
"href": "events.html#p_dungeon",
"en": "A Wounded Traveller (ev_d_traveller)",
"zh": "受傷的旅人（ev_d_traveller）",
"page": "Events"
},
{
"href": "events.html#p_dungeon",
"en": "An Old Pack (ev_d_pack)",
"zh": "舊背包（ev_d_pack）",
"page": "Events"
},
{
"href": "events.html#p_dungeon",
"en": "The Girl by the Stairs (ev_d_sister)",
"zh": "樓梯口的女孩（ev_d_sister）",
"page": "Events"
},
{
"href": "events.html#p_dungeon",
"en": "A Cold Campfire (ev_d_camp)",
"zh": "熄滅的營火（ev_d_camp）",
"page": "Events"
},
{
"href": "events.html#p_dungeon",
"en": "The Light of a Lantern (ev_d_brother)",
"zh": "提燈的光（ev_d_brother）",
"page": "Events"
},
{
"href": "events.html#p_weapon_unlocks",
"en": "Beat the monster with the material (SwordBuildMonsterDiedEvent)",
"zh": "打倒持有材料的怪物（SwordBuildMonsterDiedEvent）",
"page": "Events"
},
{
"href": "events.html#p_weapon_unlocks",
"en": "Beat the monster with the material (StaffBuildMonsterDiedEvent)",
"zh": "打倒持有材料的怪物（StaffBuildMonsterDiedEvent）",
"page": "Events"
},
{
"href": "events.html#p_weapon_unlocks",
"en": "Beat the monster with the material (MemoryBladeBuildMonsterDiedEvent)",
"zh": "打倒持有材料的怪物（MemoryBladeBuildMonsterDiedEvent）",
"page": "Events"
},
{
"href": "events.html#p_weapon_unlocks",
"en": "Beat the monster with the material (LongBowBuildMonsterDiedEvent)",
"zh": "打倒持有材料的怪物（LongBowBuildMonsterDiedEvent）",
"page": "Events"
},
{
"href": "events.html#p_weapon_unlocks",
"en": "Beat the monster with the material (WarHammerBuildMonsterDiedEvent)",
"zh": "打倒持有材料的怪物（WarHammerBuildMonsterDiedEvent）",
"page": "Events"
},
{
"href": "events.html#p_weapon_unlocks",
"en": "Beat the monster with the material (GreatswordBuildMonsterDiedEvent)",
"zh": "打倒持有材料的怪物（GreatswordBuildMonsterDiedEvent）",
"page": "Events"
},
{
"href": "magic.html#spells",
"en": "Spark Needle",
"zh": "雷針",
"page": "Magic"
},
{
"href": "magic.html#spells",
"en": "Thunder Lance",
"zh": "雷槍",
"page": "Magic"
},
{
"href": "magic.html#spells",
"en": "Chain Storm",
"zh": "鎖雷",
"page": "Magic"
},
{
"href": "magic.html#spells",
"en": "Sky Hammer",
"zh": "天雷鎚",
"page": "Magic"
},
{
"href": "magic.html#spells",
"en": "Thousand-Bolt Verdict",
"zh": "萬雷審判",
"page": "Magic"
},
{
"href": "magic.html#spells",
"en": "Glimmer Shot",
"zh": "微光彈",
"page": "Magic"
},
{
"href": "magic.html#spells",
"en": "Radiant Arrow",
"zh": "光矢",
"page": "Magic"
},
{
"href": "magic.html#spells",
"en": "Halo Burst",
"zh": "光環爆",
"page": "Magic"
},
{
"href": "magic.html#spells",
"en": "Sunwheel Lance",
"zh": "日輪槍",
"page": "Magic"
},
{
"href": "magic.html#spells",
"en": "Dawnfall",
"zh": "曙光降臨",
"page": "Magic"
},
{
"href": "magic.html#spells",
"en": "Shade Bolt",
"zh": "暗影彈",
"page": "Magic"
},
{
"href": "magic.html#spells",
"en": "Night Fang",
"zh": "夜牙",
"page": "Magic"
},
{
"href": "magic.html#spells",
"en": "Void Rift",
"zh": "虛空裂隙",
"page": "Magic"
},
{
"href": "magic.html#spells",
"en": "Abyss Maw",
"zh": "深淵之口",
"page": "Magic"
},
{
"href": "magic.html#spells",
"en": "Eclipse",
"zh": "日蝕",
"page": "Magic"
},
{
"href": "magic.html#spells",
"en": "Venom Needle",
"zh": "毒針",
"page": "Magic"
},
{
"href": "magic.html#spells",
"en": "Toxic Mist",
"zh": "毒霧",
"page": "Magic"
},
{
"href": "magic.html#spells",
"en": "Blight Bloom",
"zh": "腐花綻放",
"page": "Magic"
},
{
"href": "magic.html#spells",
"en": "Plague Serpent",
"zh": "瘟蛇",
"page": "Magic"
},
{
"href": "magic.html#spells",
"en": "Miasma Sea",
"zh": "瘴氣之海",
"page": "Magic"
}
];
