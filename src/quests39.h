static int qnotice=-1,qlife,qgroup,qcursor;
static int qdisplay(int pos){return pos;}
static int qgroupof(int id){for(int j=0;j<Q_GROUPS;j++)for(int p=qstart[j];p<qstart[j+1];p++)if(qdisplay(p)==id)return j;return -1;}
static int qqueue[Q_COUNT+Q_GROUPS],qread,qwrite;
static void qresetnotice(void){qnotice=-1;qlife=qread=qwrite=0;}
static void questworldreset(void){qgroup=qcursor=0;qresetnotice();}
static void qnextnotice(void){if(qread==qwrite){qresetnotice();return;}qnotice=qqueue[qread++];qlife=180;if(qnotice>=Q_COUNT)soundplay(S_QUEST);}
static void qnotify(int id){named_notice(id>=Q_COUNT?"QUEST COMPLETE - ":"TASK COMPLETE - ",id>=Q_COUNT?qgroups[id-Q_COUNT]:qnames[id]);if(qwrite<Q_COUNT+Q_GROUPS)qqueue[qwrite++]=id;if(!qlife)qnextnotice();}
static void qticknotice(void){if(qlife>0&&!--qlife)qnextnotice();}
static int qdone(int i){return !!(g.questdone[i/32]&(1u<<(i%32)));}
static int qseen(int i){return !!(g.questseen[i/32]&(1u<<(i%32)));}
static int qunlocked(int i){return (qgate[i]<0||qdone(qgate[i]))&&(qparent[i]<0||qdone(qparent[i]))&&(i!=Q_FIRST||qdone(Q_FINDCHEST))&&(i!=Q_IRON||qdone(Q_FURNACE))&&(i!=Q_GLASS||qdone(Q_COAL))&&(i!=Q_LANTERN||(qdone(Q_SLIME)&&qdone(Q_SAND)));}
static void questresolve(void){for(int pass=0;pass<Q_COUNT;pass++){int changed=0;for(int i=0;i<Q_COUNT;i++)if(qseen(i)&&!qdone(i)&&qunlocked(i)){changed=1;g.questdone[i/32]|=1u<<(i%32);qnotify(i);int group=qgroupof(i),all=1;for(int p=qstart[group];p<qstart[group+1];p++)if(!qdone(qdisplay(p)))all=0;if(all)qnotify(Q_COUNT+group);if(i==Q_WHARV)g.questrewards|=1;}if(!changed)break;}}
static void questevent(int i){if(i<0||i>=Q_COUNT||qseen(i))return;g.questseen[i/32]|=1u<<(i%32);questresolve();}
static void questacquire(int id){if(cheats)return;switch(id){case I_BLACK_WOOL:case I_BLUE_WOOL:case I_BROWN_WOOL:case I_CYAN_WOOL:case I_GRAY_WOOL:case I_GREEN_WOOL:case I_LIGHT_BLUE_WOOL:case I_LIGHT_GRAY_WOOL:case I_LIME_WOOL:case I_MAGENTA_WOOL:case I_ORANGE_WOOL:case I_PINK_WOOL:case I_PURPLE_WOOL:case I_RED_WOOL:case I_WHITE_WOOL:case I_YELLOW_WOOL:questevent(Q_WOOL);break;}static const int items[]={I_COAL,I_ENCHANTER,I_AWKWARD_POTION,I_HEAVENLY_BERRIES,I_HELLISH_BERRIES,I_SCALE,I_SHARD,I_KEY,I_CLOUD,I_SAND};static const int tasks[]={Q_COAL,Q_ENCHANTER,Q_AWKWARD,Q_HEAVEN,Q_HELL,Q_SCALE,Q_SHARD,Q_KEY,Q_CLOUD,Q_SAND};for(int i=0;i<10;i++)if(id==items[i]&&!qseen(tasks[i]))questevent(tasks[i]);}
static void questcraft(int id){if(cheats)return;switch(id){
case I_WORKBENCH:questevent(Q_WORKBENCH);break;
case I_PLANK:questevent(Q_PLANK);break;
case I_WOOD_DOOR:questevent(Q_DOOR);break;
case I_PLANK_WALL:questevent(Q_WALL);break;
case I_LOOM:questevent(Q_LOOM);break;
case I_BLACK_BED:case I_BLUE_BED:case I_BROWN_BED:case I_CYAN_BED:case I_GRAY_BED:case I_GREEN_BED:case I_LIGHT_BLUE_BED:case I_LIGHT_GRAY_BED:case I_LIME_BED:case I_MAGENTA_BED:case I_ORANGE_BED:case I_PINK_BED:case I_PURPLE_BED:case I_RED_BED:case I_WHITE_BED:case I_YELLOW_BED:questevent(Q_BED);break;
case I_WOOD_HOE:questevent(Q_HOE);break;
case I_WOOD_PICKAXE:questevent(Q_WOODPICK);break;
case I_OVEN:questevent(Q_OVEN);break;
case I_BAKED_POTATO:questevent(Q_BAKED);break;
case I_BREAD:questevent(Q_BREAD);break;
case I_ROCK_PICKAXE:questevent(Q_ROCKPICK);break;
case I_FURNACE:questevent(Q_FURNACE);break;
case I_IRON:questevent(Q_IRON);break;
case I_ANVIL:questevent(Q_ANVIL);break;
case I_IRON_ARMOR:questevent(Q_IRONARMOR);break;
case I_GLASS:questevent(Q_GLASS);break;
case I_GLASS_BOTTLE:questevent(Q_BOTTLE);break;
case I_ESCAPE_POTION:questevent(Q_ESCAPE);break;
case I_HEALTH_POTION:questevent(Q_HEALTH);break;
case I_GOLD:questevent(Q_GOLD);break;
case I_LANTERN:questevent(Q_LANTERN);break;
case I_GOLD_BOW:questevent(Q_GOLDBOW);break;

case I_GEM_PICKAXE:questevent(Q_GEMPICK);break;
case I_GEM_ARMOR:questevent(Q_GEMARMOR);break;
case I_SNAKE_ARMOR:questevent(Q_SNAKEARMOR);break;
case I_IRON_SWORD:questevent(Q_IRONSWORD);break;}}
static void questrewards(void){if((g.questrewards&1)&&bagroom(g.invqty,I_WHEAT_SEEDS)>=8){g.questrewards&=~1u;itemgain(I_WHEAT_SEEDS,8);}}

static void questnear39(void){if(g.depth==5&&!qseen(Q_FINDWIZ)){for(int i=0;i<MOBMAX;i++)if(mobs[i].hp>0&&mobs[i].type==AIRWIZARD&&absint(mobs[i].x-px)<144&&absint(mobs[i].y-py)<88)questevent(Q_FINDWIZ);}if(g.depth!=3&&g.depth!=4)return;for(int y=g.y-5;y<=g.y+5;y++)for(int x=g.x-9;x<=g.x+9;x++)if(in(x,y)){int t=tile(x,y);if(g.depth==3&&t==DOWN){questevent(Q_FINDDUN);if(g.bosswon[0])questevent(Q_SEAL);}if(g.depth==4&&t==110)questevent(Q_FINDCHEST);if(g.depth==4&&t==111)questevent(Q_STATUE);}}
