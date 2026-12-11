static int booktype,bookline;
/* Consume from inventory, never equip or copy the selected stack. */
static int consume50(int id,int index){
 if(!consumable50(id)||index<0||index>=itemcount(id))return 0;
 int food=foodvalue50(id);
 if(food){if(g.hunger>=10){notice("FULL HUNGER");return 1;}if(!g.stamina&&!g.effects[P_ENERGY]){notice("NEED STAMINA");return 1;}
  if(invremove(id,index,1)!=1)return 1;
  if(!g.effects[P_ENERGY])g.stamina=g.stamina>2?g.stamina-2:0;regen=36;g.hunger+=food;if(g.hunger>10)g.hunger=10;notice("ATE FOOD");return 1;}
 if(id==I_AWKWARD_POTION){notice("BREWING INGREDIENT");return 1;}
 if(id==I_OBSIDIAN_HEART){if(g.extrahealth>=10){notice("MAX HEALTH REACHED");return 1;}if(invremove(id,index,1)==1){g.extrahealth+=2;g.hp+=2;notice("MAX HEALTH INCREASED");}return 1;}
 if(id==I_HEALTH_POTION&&g.hp>=maxhp()){notice("FULL HEALTH");return 1;}
 if(id==I_ESCAPE_POTION){if(!g.depth){notice("CANNOT ESCAPE HERE");return 1;}if(g.riding&&itemcount(I_BOAT)>=itemlimit(I_BOAT)){notice("MAKE ROOM FOR BOAT");return 1;}}
 int p=-1;for(int i=0;i<9;i++)if(id==effectids[i])p=i;
 if(p<0&&id!=I_HEALTH_POTION&&id!=I_ESCAPE_POTION)return 0;
 /* A full bag can return the bottle as a world drop. If neither destination
    is available, reject before consuming; do not lose the bottle. */
 H projected[ITEM_COUNT];for(int i=0;i<ITEM_COUNT;i++)projected[i]=g.invqty[i];projected[id]--;
 if(id==I_ESCAPE_POTION&&g.riding)projected[I_BOAT]++;
 if(!bagroom(projected,I_GLASS_BOTTLE)){int space=0;for(int i=0;i<DROPMAX;i++)if(!g.drops[i].qty){space=1;break;}if(!space){notice("NO ROOM FOR BOTTLE");return 1;}}
 if(invremove(id,index,1)!=1)return 1;
 if(id==I_ESCAPE_POTION){changelevel(g.depth==5?0:g.depth-1);recover_position();syncpos();}
 if(!itemgain(I_GLASS_BOTTLE,1))dropitem(I_GLASS_BOTTLE,1,px,py,0);
 if(p>=0){g.effects[p]=effectduration[p];potion_notice(id," ACTIVE");}
 else if(id==I_HEALTH_POTION){g.hp+=5;if(g.hp>maxhp())g.hp=maxhp();potion_notice(id," USED");}
 else{potion_notice(id," USED");mode=0;}
 return 1;
}
static int specialuse(int id){if(!itemcount(id))return 0;if(consumable50(id)){notice("USE FROM INVENTORY");return 1;}if(id==I_BOOK||id==I_ANTIDIOUS){booktype=id;bookline=0;mode=12;return 1;}if(id==I_TOTEM_OF_AIR||id==I_OBSIDIAN_POPPET){if(summonboss(id==I_TOTEM_OF_AIR?0:1))itemgain(id,-1);return 1;}return 0;}
/* Additional item interactions. Unsupported original items remain inventory items;
   they are not treated as if their Java mechanics had been ported. */
static int catalogdamage(int id){switch(id){case I_WOOD_CLAYMORE:return 3+rnd()%4;case I_ROCK_CLAYMORE:return 6+rnd()%7;case I_IRON_CLAYMORE:return 9+rnd()%16;case I_GOLD_CLAYMORE:return 12+rnd()%31;case I_GEM_CLAYMORE:return 15+rnd()%52;default:return 0;}}
static int cropkind(int t){return t==CROP||t==WHEAT||(t>=POTATOCROP&&t<=HELLCROP);}
/* CropTile uses 3 stage bits, 3 moisture bits and 9 fertilizer bits.
   The existing two tile bytes have space for these plus an encoding flag.
   Unmarked values are the pre-existing native age scale and quantized fertilizer.
   No save header, World layout, or migration pass is changed. */
static int cropstage37(int j){int t=g.map[j],a=g.age[j];if(t==WHEAT)return 7;if(a&128)return a&7;int stage=a*7/(t==CROP?20:80);return stage>7?7:stage;}
static int cropfert37(int j){return (g.age[j]&128)?(((g.age[j]>>3)&15)<<5)|(g.damage[j]>>3):(g.damage[j]>>3)*16;}
static void cropset37(int j,int stage,int moisture,int fertilizer){if(fertilizer<0)fertilizer=0;if(fertilizer>511)fertilizer=511;g.age[j]=128|((fertilizer>>5)<<3)|(stage&7);g.damage[j]=((fertilizer&31)<<3)|(moisture&7);}
static int fertilizer_amount37(int f){return f<100?40:f<200?30:f<300?25:f<400?20:10;}
static int cropitem(int t){return t==POTATOCROP?I_POTATO:t==CARROTCROP?I_CARROT:t==TOMATOCROP?I_TOMATO:t==HEAVENCROP?I_HEAVENLY_BERRIES:I_HELLISH_BERRIES;}
static int placementtile44(int id){int t=placefor(id);if(id==I_ACORN)t=SAPLING;else if(id==I_WHEAT_SEEDS)t=CROP;else if(id==I_GRASS_SEEDS)t=GRASS;else if(id==I_TORCH)t=TORCH;else if(id==I_DIRT)t=DIRT;else if(id==I_NATURAL_ROCK)t=ROCK;else if(id==I_SAND)t=SAND;else if(id==I_CACTUS)t=CACTUS;else if(id==I_STONE)t=FLOOR;else if(id==I_FARMLAND)t=FARM;else if(id==I_HOLE)t=HOLE;else if(id==I_PATH)t=PATH;else if(id==I_LAVA)t=LAVA;else if(id==I_WATER)t=WATER;else if(id==I_POTATO)t=POTATOCROP;else if(id==I_CARROT)t=CARROTCROP;else if(id==I_TOMATO_SEEDS)t=TOMATOCROP;else if(id==I_HEAVENLY_BERRIES)t=HEAVENCROP;else if(id==I_HELLISH_BERRIES)t=HELLCROP;return t;}
static int placementpreview44(int id){if(id<0||id>=ITEM_COUNT)return 0;for(int i=0;i<(int)(sizeof flowers/sizeof flowers[0]);i++)if(id==flowers[i])return 1;return placementtile44(id)>=0||id==I_CLOUD||id==I_WATER_BUCKET||id==I_LAVA_BUCKET;}
static int catalogplace(int x,int y,int id){if(!in(x,y)||!itemcount(id))return 0;int t=placementtile44(id),idx=y*W+x,old=g.map[idx];for(int i=0;i<(int)(sizeof flowers/sizeof flowers[0]);i++)if(id==flowers[i]){if(old!=GRASS){notice("NEEDS GRASS");return 1;}itemgain(id,-1);g.map[idx]=FLOWER;g.age[idx]=i+1;g.damage[idx]=0;notice("FLOWER PLANTED");return 1;}if(id==I_GRASS_SEEDS&&old!=DIRT){notice("NEEDS DIRT");return 1;}if(id==I_CLOUD){if(g.depth!=5||old!=HOLE){notice("NEEDS SKY VOID");return 1;}itemgain(id,-1);g.map[idx]=DIRT;g.age[idx]=g.damage[idx]=0;return 1;}if(id==I_BOAT){if(old!=WATER||g.riding||occupied(x,y)){notice("FACE CLEAR WATER");return 1;}itemgain(id,-1);g.map[idx]=109;g.age[idx]=WATER+1;return 1;}
 if(t<0)return 0;if(t==TORCH&&(old==FARM||old==HOLE)){notice("NEEDS SOLID GROUND");return 1;}if((old==FARM||old==HOLE)&&(furnitureitem(id)||id==I_SIGN||doorindex(t)>=0||wallindex(t)>=0||fenceindex(t)>=0)){notice("NEEDS SOLID GROUND");return 1;}if(old!=FARM&&old!=HOLE&&old!=GRASS&&old!=DIRT&&old!=SAND&&old!=FLOOR&&!(constructionfloor(old)&&(id==I_TORCH||furnitureitem(id)||id==I_SIGN||doorindex(t)>=0||wallindex(t)>=0||fenceindex(t)>=0))){notice("SPACE BLOCKED");return 1;}if(cropkind(t)&&old!=FARM){notice("TILL GROUND FIRST");return 1;}if((t==LAVA||t==WATER)&&old!=HOLE){notice("NEEDS HOLE");return 1;}if(t==CACTUS&&old!=SAND){notice("NEEDS SAND");return 1;}if(t==SAPLING&&old!=GRASS){notice("NEEDS GRASS");return 1;}if(solidtile(t)){if(overlaps_tile(x,y,px,py)){notice("STEP BACK TO PLACE");return 1;}for(int i=0;i<MOBMAX;i++)if(mobs[i].hp>0&&overlaps_tile(x,y,mobs[i].x,mobs[i].y)){notice("SPACE OCCUPIED");return 1;}}int wet=old==FARM?g.age[idx]&7:0;if(id==I_WHEAT_SEEDS)questevent(Q_WPLANT);itemgain(id,-1);g.map[idx]=t;g.age[idx]=(t==TORCH||placeditem(t)>=0)?basecode(old):0;g.damage[idx]=cropkind(t)?wet:0;if(cropkind(t))cropset37(idx,0,wet,0);if(id==I_ACORN)questevent(Q_ACORN);notice("ITEM PLACED");return 1;}
static int bowtier(int id){switch(id){case I_WOOD_BOW:return 0;case I_ROCK_BOW:return 1;case I_IRON_BOW:return 2;case I_GOLD_BOW:return 3;case I_GEM_BOW:return 4;default:return -1;}}
static int cataloguse(int x,int y){if(!g.active)return 0;int id=g.active-1;if(!itemcount(id)){g.active=0;return 0;}if(consumable50(id)){notice("USE FROM INVENTORY");return 1;}
 if(fishlevel(id)>=0){if(tile(x,y)==WATER&&tile(g.x,g.y)!=WATER&&!g.fishwait){int remaining=getcond(g.invwear,id,g.heldslot);if(remaining<=1){invremove(id,g.heldslot,1);notice("FISHING ROD BROKE");return 1;}if(!setcond(g.invwear,id,g.heldslot,remaining-1)){notice("CANNOT TRACK ROD WEAR");return 1;}g.fishwait=120;notice("FISHING...");}else if(!g.fishwait)notice("FACE WATER TO FISH");return 1;}
 if(clothingcolor(id)!=0xffffffffu){int old=wornclothes();if(old==id){notice("ALREADY WEARING CLOTHES");return 1;}itemgain(id,-1);if(!itemgain(old,1))rewarddrop(old,1,px,py);g.clothing=id+1;notice("CLOTHES CHANGED");return 1;}
 if(armorlevel(id)){
  if(g.stamina<9&&!g.effects[P_ENERGY]){notice("NEED STAMINA");return 1;}
  int old=g.armor-1,condition=getcond(g.invwear,id,g.heldslot);
  /* Stage the whole exchange before changing equipped gear or stamina. The
     selected armor frees one inventory slot even when the bag is full. */
  H qty[ITEM_COUNT];WearRecord wear[WEARMAX];
  for(int i=0;i<ITEM_COUNT;i++)qty[i]=g.invqty[i];
  for(int i=0;i<WEARMAX;i++)wear[i]=g.invwear[i];
  if(!bagremove(qty,wear,id,g.heldslot,1)){notice("ITEM NOT OWNED");return 1;}
  if(old>=0&&g.armorhp>0&&bagadd(qty,wear,old,1,g.armorhp,1)!=1){notice("CANNOT STORE OLD ARMOR");return 1;}
  for(int i=0;i<ITEM_COUNT;i++)g.invqty[i]=qty[i];
  for(int i=0;i<WEARMAX;i++)g.invwear[i]=wear[i];
  g.active=0;g.equip=HAND;g.heldslot=0;syncmirror(id);if(old>=0&&old!=id)syncmirror(old);
  if(!g.effects[P_ENERGY])g.stamina-=9;regen=36;g.armor=id+1;g.armorhp=condition;g.armorbuffer=0;
  notice(old>=0?"ARMOR SWAPPED":"ARMOR EQUIPPED");return 1;
 }
 if(id==I_EMPTY_BUCKET&&(tile(x,y)==WATER||tile(x,y)==LAVA)){int filled=tile(x,y)==WATER?I_WATER_BUCKET:I_LAVA_BUCKET;itemgain(id,-1);if(itemgain(filled,1))equipcatalog(filled);else rewarddrop(filled,1,px,py);g.map[y*W+x]=HOLE;g.age[y*W+x]=0;notice("BUCKET FILLED");return 1;}
 if(id==I_WATER_BUCKET||id==I_LAVA_BUCKET){int t=tile(x,y);if(t!=HOLE&&!(t==LAVA&&id==I_WATER_BUCKET)){notice("NEEDS HOLE OR LAVA");return 1;}if(occupied(x,y))return 1;itemgain(id,-1);if(itemgain(I_EMPTY_BUCKET,1))equipcatalog(I_EMPTY_BUCKET);else rewarddrop(I_EMPTY_BUCKET,1,px,py);g.map[y*W+x]=t==LAVA?placefor(I_RAW_OBSIDIAN):id==I_WATER_BUCKET?WATER:LAVA;g.age[y*W+x]=0;if(id==I_WATER_BUCKET&&t==HOLE){for(int d=0;d<4;d++){int xx=x+dx[d],yy=y+dy[d];if(in(xx,yy)&&tile(xx,yy)==LAVA){g.map[yy*W+xx]=placefor(I_RAW_OBSIDIAN);g.age[yy*W+xx]=0;}}}notice(t==LAVA?"OBSIDIAN CREATED":"BUCKET EMPTIED");return 1;}
 if(id==I_SHEARS){for(int i=0;i<MOBMAX;i++){Mob*m=&mobs[i];if(m->hp>0&&m->type==SHEEP&&absint(m->x-(x*16+8))+absint(m->y-(y*16+8))<16&&!m->sheared){m->sheared=1;rewarddrop(I_WHITE_WOOL,1+rnd()%3,m->x,m->y);notice("SHEEP SHEARED");wearitem(id);return 1;}}}
 if(id==I_WATERING_CAN){int t=tile(x,y);int content=displaycond(g.invwear,id,g.heldslot);if(t==WATER){if(setcond(g.invwear,id,g.heldslot,1)){g.watercan=1800;notice("CAN REFILLED");}else notice("CANNOT TRACK CAN");return 1;}if(!content){notice("REFILL WATERING CAN");return 1;}if(t==FARM||cropkind(t)||t==DIRT||t==GRASS){if(!setcond(g.invwear,id,g.heldslot,1802-content)){notice("CANNOT TRACK CAN");return 1;}g.watercan=content-1;effectadd(x*16+8,y*16+8,1,4);int idx=y*W+x;if(t==FARM)g.age[idx]=7;else if(cropkind(t)){int f=cropfert37(idx);if(f<150)f++;cropset37(idx,cropstage37(idx),g.damage[idx]&7,f);}else if(t==GRASS&&rnd()%60==0)g.map[idx]=FLOWER;else if(t==DIRT){for(int d=0;d<4;d++)if(tile(x+dx[d],y+dy[d])==GRASS){if(rnd()%10==0)g.map[idx]=GRASS;break;}}notice("CROP WATERED");}return 1;}
 if(id==I_FERTILIZER&&cropkind(tile(x,y))){int idx=y*W+x,f=cropfert37(idx);itemgain(id,-1);cropset37(idx,cropstage37(idx),g.damage[idx]&7,f+fertilizer_amount37(f));effectadd(x*16+8,y*16+8,3,4);notice("CROP FERTILIZED");return 1;}
 int tier=bowtier(id);if(tier>=0){if((!g.stamina&&!g.effects[P_ENERGY])||!itemcount(I_ARROW)){notice("NEED ARROWS OR STAMINA");return 1;}itemgain(I_ARROW,-1);if(!g.effects[P_ENERGY])g.stamina--;regen=36;attacktime=10;attackdir=g.dir;attackitem=0;shotspawn(px,py,g.dir,tier,1);notice("ARROW FIRED");wearitem(id);return 1;}
 if(catalogplace(x,y,id))return 1;return 0;}
/* Original ordered fishing table rolls, not normalized weights. */
static int fishingtable(int level,int roll){static const int chances[4][4]={{54,49,46,45},{49,44,41,40},{46,40,37,35},{43,37,33,30}};if(roll>=chances[level][0])return 0;if(roll>=chances[level][1])return 1;if(roll>=chances[level][2])return 2;if(roll>=chances[level][3])return 3;return -1;}
static int fishingloot(int table){static const int junk[]={I_CLOTH,I_LEATHER,I_BONE,I_SLIME,I_WOOD},jc[]={33,20,33,20,10};static const int tools[5][3]={{I_WOOD_PICKAXE,I_WOOD_AXE,I_WOOD_SHOVEL},{I_ROCK_PICKAXE,I_ROCK_AXE,I_ROCK_SHOVEL},{I_IRON_PICKAXE,I_IRON_AXE,I_IRON_SHOVEL},{I_GOLD_PICKAXE,I_GOLD_AXE,I_GOLD_SHOVEL},{I_GEM_PICKAXE,I_GEM_AXE,I_GEM_SHOVEL}},tc[]={50,50,25,25,25};static const int rare[]={I_GUNPOWDER,I_GEM,I_BOOK,I_GOLD_APPLE},rc[]={25,2,15,10};if(table==0){return I_RAW_FISH;}else if(table==1){for(int i=0;i<5;i++)if(rnd()%100<jc[i])return i==0?(rnd()%2?I_CLOTH:I_LEATHER):junk[i];}else if(table==2){for(int i=0;i<5;i++)if(rnd()%100<tc[i])return tools[i][rnd()%3];}else if(table==3){for(int i=0;i<4;i++)if(rnd()%100<rc[i])return rare[i];}return -1;}
static void catalogstep(void){if(g.fishwait&&!--g.fishwait){int level=fishlevel(heldid());if(level<0)return;int table=fishingtable(level,rnd()%100);if(table<0){notice("NOTHING CAUGHT");return;}int id=fishingloot(table);if(id>=0){rewarddrop(id,1,px,py);item_notice(id,1,"CAUGHT");}else notice("NOTHING CAUGHT");}}
