/* Inventory bridge: one canonical quantity per item, including v0.5 save fields. */
static const int toolitems[25]={I_WOOD_AXE,I_WOOD_PICKAXE,I_WOOD_SWORD,I_WOOD_HOE,I_WOOD_SHOVEL,I_ROCK_AXE,I_ROCK_PICKAXE,I_ROCK_SWORD,I_ROCK_HOE,I_ROCK_SHOVEL,I_IRON_AXE,I_IRON_PICKAXE,I_IRON_SWORD,I_IRON_HOE,I_IRON_SHOVEL,I_GOLD_AXE,I_GOLD_PICKAXE,I_GOLD_SWORD,I_GOLD_HOE,I_GOLD_SHOVEL,I_GEM_AXE,I_GEM_PICKAXE,I_GEM_SWORD,I_GEM_HOE,I_GEM_SHOVEL};
static const int lootitems[10]={I_LEATHER,I_RAW_BEEF,I_RAW_PORK,I_WHITE_WOOL,I_CLOTH,I_BONE,I_ARROW,I_GUNPOWDER,I_SCALE,I_SHARD};
static const int resourceitems[13]={I_ANVIL,I_GOLD_ORE,I_GOLD,I_GEM,I_LAPIS,I_SLIME,I_SAND,I_GLASS,I_APPLE,I_STEAK,I_COOKED_PORK,I_STRING,I_PLANK};
static int itemtool(int id){for(int i=0;i<25;i++)if(toolitems[i]==id)return i;return -1;}
static int *itemlegacy(int id){switch(id){case I_WOOD:return &g.wood;case I_STONE:return &g.stone;case I_BREAD:return &g.food;case I_ACORN:return &g.seed;case I_IRON_ORE:return &g.ore;case I_COAL:return &g.coal;case I_IRON:return &g.iron;case I_WHEAT:return &g.wheat;case I_WORKBENCH:return &g.bench;case I_FURNACE:return &g.furnace;case I_OVEN:return &g.oven;case I_TORCH:return &g.torches;}for(int i=0;i<10;i++)if(lootitems[i]==id)return &g.loot[i];for(int i=0;i<13;i++)if(resourceitems[i]==id)return &g.res[i];return 0;}
/* Original ArmorItem.java and ClothingItem.java definitions. */
static int armorlevel(int id){switch(id){case I_LEATHER_ARMOR:return 1;case I_SNAKE_ARMOR:return 2;case I_IRON_ARMOR:return 3;case I_GOLD_ARMOR:return 4;case I_GEM_ARMOR:return 5;default:return 0;}}
static int armorcap(int id){static const int caps[]={0,30,40,50,70,100};return caps[armorlevel(id)];}
static U clothingcolor(int id){switch(id){case I_RED_CLOTHES:return 0xcc0000;case I_BLUE_CLOTHES:return 0x0000cc;case I_GREEN_CLOTHES:return 0x00cc00;case I_YELLOW_CLOTHES:return 0xcccc00;case I_BLACK_CLOTHES:return 0x333333;case I_ORANGE_CLOTHES:return 0xff6600;case I_PURPLE_CLOTHES:return 0x660099;case I_CYAN_CLOTHES:return 0x006699;case I_REG_CLOTHES:return 0x333300;default:return 0xffffffffu;}}
static int wornclothes(void){return g.clothing?g.clothing-1:I_REG_CLOTHES;}
static int maxdur(int id){int t=itemtool(id);static const int base[]={34,38,52,30,34};if(t>=0)return base[t%5]*(t/5+1);if(id==I_SHEARS)return 42;static const int bows[]={I_WOOD_BOW,I_ROCK_BOW,I_IRON_BOW,I_GOLD_BOW,I_GEM_BOW},clay[]={I_WOOD_CLAYMORE,I_ROCK_CLAYMORE,I_IRON_CLAYMORE,I_GOLD_CLAYMORE,I_GEM_CLAYMORE};for(int i=0;i<5;i++){if(id==bows[i])return 30*(i+1);if(id==clay[i])return 44*(i+1);}return 0;}
static void mirrorqty(int id,int n){int t=itemtool(id);if(t>=0){int yes=n>0;if(t==0)g.axe=yes;else if(t==1)g.pick=yes;else if(t==2)g.sword=(g.sword&~1)|yes;else if(t==7)g.sword=(g.sword&~2)|(yes?2:0);else g.tools[t]=yes;}else{int*v=itemlegacy(id);if(v)*v=n;else g.catalog[id]=n;}}
/* Java FoodItem feed values; raw planting crops are not FoodItems. */
static int foodvalue50(int id){switch(id){case I_APPLE:case I_RAW_PORK:case I_RAW_BEEF:case I_RAW_FISH:case I_BAKED_POTATO:return 1;case I_BREAD:return 2;case I_COOKED_FISH:case I_COOKED_PORK:case I_STEAK:return 3;case I_GOLD_APPLE:return 10;default:return 0;}}
static int consumable50(int id){switch(id){case I_AWKWARD_POTION:case I_SPEED_POTION:case I_LIGHT_POTION:case I_SWIM_POTION:case I_ENERGY_POTION:case I_REGEN_POTION:case I_TIME_POTION:case I_LAVA_POTION:case I_SHIELD_POTION:case I_HASTE_POTION:case I_HEALTH_POTION:case I_ESCAPE_POTION:case I_OBSIDIAN_HEART:return 1;default:return foodvalue50(id)>0;}}
#include "inventory15.h"
static const int flowers[]={I_ROSE,I_OXEYE_DAISY,I_SUNFLOWER,I_ALLIUM,I_BLUE_ORCHID,I_CORNFLOWER,I_DANDELION,I_HYDRANGEA,I_IRIS,I_ORANGE_TULIP,I_PINK_TULIP,I_RED_TULIP,I_WHITE_TULIP,I_PEONY,I_PERIWINKLE,I_PINK_LILY,I_WHITE_LILY,I_POPPY,I_VIOLET};
static int flowerid(int x,int y){if(in(x,y)&&g.map[y*W+x]==FLOWER&&g.age[y*W+x]>0&&g.age[y*W+x]<=sizeof flowers/sizeof flowers[0])return flowers[g.age[y*W+x]-1];U h=(U)(y*W+x)*2654435761u;h^=h>>16;return flowers[h%(sizeof flowers/sizeof flowers[0])];}
static const int placetypes[]={I_PLANK,I_ORNATE_WOOD,I_PLANK_WALL,I_WOOD_DOOR,I_WOOD_FENCE,I_STONE_BRICK,I_ORNATE_STONE,I_STONE_WALL,I_STONE_DOOR,I_STONE_FENCE,I_RAW_OBSIDIAN,I_OBSIDIAN_BRICK,I_ORNATE_OBSIDIAN,I_OBSIDIAN_WALL,I_OBSIDIAN_DOOR,I_OBSIDIAN_FENCE,I_LANTERN,I_IRON_LANTERN,I_GOLD_LANTERN,I_CHEST,I_TNT,I_COMPOSTER,I_WHITE_BED,I_BLACK_BED,I_RED_BED,I_GREEN_BED,I_BROWN_BED,I_BLUE_BED,I_PURPLE_BED,I_CYAN_BED,I_LIGHT_GRAY_BED,I_GRAY_BED,I_PINK_BED,I_LIME_BED,I_YELLOW_BED,I_LIGHT_BLUE_BED,I_MAGENTA_BED,I_ORANGE_BED,I_WHITE_WOOL,I_BLACK_WOOL,I_RED_WOOL,I_GREEN_WOOL,I_BROWN_WOOL,I_BLUE_WOOL,I_PURPLE_WOOL,I_CYAN_WOOL,I_LIGHT_GRAY_WOOL,I_GRAY_WOOL,I_PINK_WOOL,I_LIME_WOOL,I_YELLOW_WOOL,I_LIGHT_BLUE_WOOL,I_MAGENTA_WOOL,I_ORANGE_WOOL,I_SIGN};
#define PLACEBASE 32
#define PLACECOUNT (sizeof placetypes/sizeof placetypes[0])
static const int stationitems[]={-1,I_WORKBENCH,I_FURNACE,I_OVEN,I_ANVIL,I_LOOM,I_DYE_VAT,I_ENCHANTER};
static const int stationtiles[]={-1,BENCH,FURNACE,OVEN,ANVIL,LOOM,DYEVAT,ENCHANTER};
static int stationtype(int t){for(int i=1;i<8;i++)if(t==stationtiles[i])return i;return 0;}
static const int spawnids[]={I_COW_SPAWNER,I_PIG_SPAWNER,I_SHEEP_SPAWNER,I_ZOMBIE_SPAWNER,I_SKELETON_SPAWNER,I_CREEPER_SPAWNER,I_SNAKE_SPAWNER,I_KNIGHT_SPAWNER,I_SLIME_SPAWNER};
static int spawnertype(int id){for(int i=0;i<9;i++)if(id==spawnids[i])return i;return -1;}
static int placeditem(int t){if(t>=100&&t<109)return spawnids[t-100];if(t==109)return I_BOAT;if(t==110||t==112)return I_DUNGEON_CHEST;int st=stationtype(t);if(st)return stationitems[st];if(t>=PLACEBASE&&t<PLACEBASE+PLACECOUNT)return placetypes[t-PLACEBASE];return -1;}
static int placefor(int id){int sp=spawnertype(id);if(sp>=0)return 100+sp;if(id==I_BOAT)return 109;if(id==I_DUNGEON_CHEST)return 110;for(int i=1;i<8;i++)if(id==stationitems[i])return stationtiles[i];for(int i=0;i<PLACECOUNT;i++)if(id==placetypes[i])return PLACEBASE+i;return -1;}
static int placewalk(int t){if((t>=100&&t<109)||t==110||t==111||t==112)return 0;if(stationtype(t))return 0;if(t<PLACEBASE||t>=PLACEBASE+PLACECOUNT)return 1;int i=t-PLACEBASE;return i==0||i==1||i==3||i==5||i==6||i==8||i==10||i==11||i==12||i==14||(i>=38&&i<=53);}
static int validtile(int t){return (t>=100&&t<=112)|| (t>=0&&t<=LAVA)||(t>=PLACEBASE&&t<PLACEBASE+PLACECOUNT)||(t>=POTATOCROP&&t<=HELLCROP);}
static int catalogstation,catshowall,catselection;
static int category;
/* Only workbench remembers its filter. Hand crafting never uses categories. */
static int remembercraft49(int station){return station==1;}
static void catalogopen(int station){mode=6;choice=remembercraft49(station)?g.craftsel[station]:0;category=remembercraft49(station)?g.craftcat[station]:0;if(category<0||category>=10)category=0;if(choice<0)choice=0;catalogstation=station;}
static void catinventory(void){mode=9;catselection=g.invsel;category=g.invcat;if(category<0||category>=10)category=0;if(catselection<0)catselection=0;catshowall=0;}
