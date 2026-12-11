#include "categories.h"
/* Native recipes: 195 original recipe rows, with v0.42 quantity balancing. */
static const char *stationnames[]={"HAND CRAFT","WORKBENCH","FURNACE","OVEN","ANVIL","LOOM","DYE VAT","ENCHANTER"};
static int stationavailable(int st){return st==0||near(stationtiles[st]);}
static int recipecount(int st){if(cheats&&st==0){int n=0;for(int id=0;id<ITEM_COUNT;id++)n+=obtainableitem(id);return n;}int n=0;for(int i=0;i<ORIGINAL_RECIPE_COUNT;i++)if(originalrecipes[i].station==st&&obtainableitem(originalrecipes[i].result))n++;return n;}
static const OriginalRecipe *recipeat(int st,int n){static OriginalRecipe freeitem;if(cheats&&st==0){for(int id=0;id<ITEM_COUNT;id++)if(obtainableitem(id)&&n--==0){freeitem=(OriginalRecipe){.result=(H)id,.quantity=1,.station=0,.n=0};return &freeitem;}return 0;}for(int i=0;i<ORIGINAL_RECIPE_COUNT;i++)if(originalrecipes[i].station==st&&obtainableitem(originalrecipes[i].result)&&n--==0)return &originalrecipes[i];return &originalrecipes[0];}
static int originalcan(const OriginalRecipe*r){if(!r||!obtainableitem(r->result)||!stationavailable(r->station))return 0;H temp[ITEM_COUNT];for(int i=0;i<ITEM_COUNT;i++)temp[i]=itemcount(i);if(!cheats)for(int j=0;j<r->n;j++){int id=r->in[j].item,n=r->in[j].qty;if(temp[id]<n)return 0;temp[id]-=n;}return bagroom(temp,r->result)>=r->quantity;}
static int originalcraft(const OriginalRecipe*r){if(!originalcan(r)){notice("NEED MATERIALS OR SPACE");return 0;}if(!cheats)for(int j=0;j<r->n;j++)itemgain(r->in[j].item,-r->in[j].qty);itemgain(r->result,r->quantity);int id=r->result;questcraft(id);soundplay(S_CRAFT);notice("RECIPE COMPLETE");return 1;}
static int filteredrecipecount(int st){if((st==0&&!cheats)||category==CAT_ALL)return recipecount(st);int n=0;if(cheats&&st==0){for(int id=0;id<ITEM_COUNT;id++)if(categorymatch(id))n++;}else for(int i=0;i<ORIGINAL_RECIPE_COUNT;i++)if(originalrecipes[i].station==st&&categorymatch(originalrecipes[i].result))n++;return n;}
static const OriginalRecipe *filteredrecipeat(int st,int n){if(n<0)return 0;if((st==0&&!cheats)||category==CAT_ALL)return n<recipecount(st)?recipeat(st,n):0;if(cheats&&st==0){for(int id=0;id<ITEM_COUNT;id++)if(categorymatch(id)&&n--==0){static OriginalRecipe freeitem;freeitem=(OriginalRecipe){.result=(H)id,.quantity=1,.station=0,.n=0};return &freeitem;}}else for(int i=0;i<ORIGINAL_RECIPE_COUNT;i++)if(originalrecipes[i].station==st&&categorymatch(originalrecipes[i].result)&&n--==0)return &originalrecipes[i];return 0;}
static int cataloglistcount(void){int n=category==CAT_ALL;for(int i=0;i<ITEM_COUNT;i++)if(categorymatch(i))n+=slotcount(itemcount(i),i);return n;}
static int catalogrow(int n,int*slot){if(slot)*slot=0;if(n<0)return -2;if(category==CAT_ALL){if(n==0)return -1;n--;}for(int j=ITEM_COUNT-1;j>=0;j--){if(!invorder[j])continue;int i=invorder[j]-1;if(!categorymatch(i))continue;int k=slotcount(itemcount(i),i);if(n<k){if(slot)*slot=n;return i;}n-=k;}return -2;}
static int catalogitemat(int n){return catalogrow(n,0);}
static void shorttext(int x,int y,const char*s,int max,U color){char buf[34];int i=0;while(i<max&&i<32&&s[i]){buf[i]=s[i];i++;}buf[i]=0;mtext(x,y,buf,color);}
static void wrappedtext(int x,int y,const char*s,int max,U color){int i=0;if(max>35)max=35;for(int row=0;row<3&&*s;row++){while(*s==' ')s++;int n=0,space=-1;while(s[n]&&n<max){if(s[n]==' ')space=n;n++;}if(s[n]&&space>0)n=space;char buf[36];for(i=0;i<n;i++)buf[i]=s[i];buf[n]=0;mtext(x,y+row*9,buf,color);s+=n;}}
static int itemconditionmax(int id){return displaycap(id); }
static int itemcondition(int id,int side){return displaycond(side?g.chestwear[chestslot]:g.invwear,id,0);}
static void drawcatalog(void){const U white=0xffffff,gray=0x898996,yellow=0xffff80;
 if(mode==6){const U white=0x202020,gray=0x666666,yellow=0x654300;int count=filteredrecipecount(catalogstation);if(choice>=count)choice=count?count-1:0;int offset=choice>9?choice-9:0;if(catalogstation!=0||cheats)categorytitle("CRAFTING");panel(8,16,184,168,catalogstation==0?"HAND CRAFT":cheats?"CHEAT CRAFT":stationnames[catalogstation]);panel(192,16,120,56,"HAVE");panel(192,80,120,104,"COST");if(!count)mtext(24,40,"NO RECIPES",gray);else{OriginalRecipe selected=*filteredrecipeat(catalogstation,choice);const OriginalRecipe*r=&selected;for(int i=offset;i<count&&i<offset+10;i++){const OriginalRecipe*q=filteredrecipeat(catalogstation,i);int yy=32+(i-offset)*14;blitpart(itemart[q->result],8,0,0,24,yy,8,0);shorttext(36,yy,itemnames[q->result],17,originalcan(q)?white:gray);if(i==choice){mtext(12,yy,">",white);mtext(180,yy,"<",white);}}blitpart(itemart[r->result],8,0,0,204,32,8,0);mnumber(216,32,itemcount(r->result),white);if(itemconditionmax(r->result)&&itemcount(r->result)){ratio_right(304,44,itemcondition(r->result,0),itemconditionmax(r->result),yellow);shorttext(204,56,itemnames[r->result],12,white);}else wrappedtext(204,44,itemnames[r->result],12,white);if(cheats)mtext(204,94,"FREE",yellow);else for(int j=0;j<r->n;j++){int yy=94+j*17;blitpart(itemart[r->in[j].item],8,0,0,204,yy,8,0);pquantity(216,yy,itemcount(r->in[j].item),r->in[j].qty);}if(!stationavailable(catalogstation))mtext(204,166,"NEED STATION",gray);}}
 else{int count=cataloglistcount();if(catselection>=count)catselection=count?count-1:0;int offset=catselection>10?catselection-10:0;char title[40];categorylabel(title,"INVENTORY");panel(8,8,304,184,title);if(!count)mtext(24,40,"NO ITEMS",gray);for(int j=offset;j<count&&j<offset+11;j++){int slot=0,id=catalogrow(j,&slot),yy=24+(j-offset)*14;if(id>=0){int qty=slotqty(itemcount(id),id,slot),xx=40;blitpart(itemart[id],8,0,0,24,yy,8,0);if(qty>1){char b[12];int len=digits(b,qty);mtext(xx,yy,b,white);xx+=(len+1)*8;}int cap=itemconditionmax(id);shorttext(xx,yy,itemnames[id],(cap?232-xx:292-xx)/8,white);if(cap)ratio_right(292,yy,displaycond(g.invwear,id,slotindex(id,slot)),cap,yellow);}else if(id==-1)mtext(40,yy,"EMPTY HAND",white);if(j==catselection){mtext(12,yy,">",white);mtext(300,yy,"<",white);}}mtext(24,176,"SLOTS",yellow);ratio_right(136,176,bagslots(g.invqty),BAGCAP,yellow);}}
/* Repair only existing damaged instances; worn armor is separate from the bag. */
typedef struct {int id,index,condition,cap,material;} RepairRow;
static int repairchoice;
static int repairmaterial(int id){
 int t=itemtool(id);static const int mats[]={I_WOOD,I_STONE,I_IRON,I_GOLD,I_GEM};
 if(t>=0)return mats[t/5];
 switch(id){
 case I_LEATHER_ARMOR:return I_LEATHER;case I_SNAKE_ARMOR:return I_SCALE;
 case I_IRON_ARMOR:case I_IRON_BOW:case I_IRON_CLAYMORE:case I_IRON_FISHING_ROD:case I_SHEARS:return I_IRON;
 case I_GOLD_ARMOR:case I_GOLD_BOW:case I_GOLD_CLAYMORE:case I_GOLD_FISHING_ROD:return I_GOLD;
 case I_GEM_ARMOR:case I_GEM_BOW:case I_GEM_CLAYMORE:case I_GEM_FISHING_ROD:return I_GEM;
 case I_ROCK_BOW:case I_ROCK_CLAYMORE:return I_STONE;
 case I_WOOD_BOW:case I_WOOD_CLAYMORE:case I_WOOD_FISHING_ROD:return I_WOOD;
 default:return -1;}}
/* At most one row per damaged inventory instance, plus worn armor. */
static int repairrows(RepairRow *rows){int n=0,id=g.armor-1,cap=armorcap(id);
 if(cap&&g.armorhp>0&&g.armorhp<cap)rows[n++]=(RepairRow){id,-1,g.armorhp,cap,repairmaterial(id)};
 for(id=0;id<ITEM_COUNT;id++){int mat=repairmaterial(id);if(mat<0)continue;cap=conditioncap(id);
  for(int i=0;i<itemcount(id);i++){int c=getcond(g.invwear,id,i);if(c<cap&&n<WEARMAX+1)rows[n++]=(RepairRow){id,i,c,cap,mat};}}
 return n;}
static int repairstation(void){return (catalogstation==1||catalogstation==4)&&stationavailable(catalogstation);}
static int repaircan(RepairRow r){return repairstation()&&(cheats||itemcount(r.material)>0);}
static void repairclamp(int n){if(repairchoice>=n)repairchoice=n?n-1:0;if(repairchoice<0)repairchoice=0;}
static void repairkey(int k,int a,int back){if(back){mode=6;return;}RepairRow rows[WEARMAX+1];int n=repairrows(rows);repairclamp(n);if(!n)return;
 if(k==273)repairchoice=(repairchoice+n-1)%n;else if(k==274)repairchoice=(repairchoice+1)%n;
 else if(a){RepairRow r=rows[repairchoice];if(!repairstation()){notice("NEED REPAIR STATION");return;}if(!repaircan(r)){notice("NEED REPAIR MATERIAL");return;}
  if(r.index<0)g.armorhp=r.cap;else{if(!setcond(g.invwear,r.id,r.index,r.cap)){notice("REPAIR FAILED");return;}syncmirror(r.id);}
  if(!cheats)itemgain(r.material,-1);soundplay(S_CRAFT);named_notice("REPAIRED - ",itemnames[r.id]);repairclamp(repairrows(rows));}}
static void drawrepair(void){RepairRow rows[WEARMAX+1];int n=repairrows(rows);repairclamp(n);const U white=0xffffff,yellow=0xffff80,gray=0xa0a0b0;
 panel(8,8,304,216,"FIX GEAR");mtext(20,20,"DAMAGED GEAR",yellow);mtext(224,20,"CONDITION",yellow);
 if(!n)mtext(24,48,"NO DAMAGED GEAR",white);
 else{int offset=repairchoice>8?repairchoice-8:0;for(int i=offset;i<n&&i<offset+9;i++){RepairRow r=rows[i];int yy=34+(i-offset)*14;U color=repaircan(r)?white:gray;
  if(i==repairchoice){box(16,yy-2,288,12,0x41418e);mtext(16,yy,">",yellow);}
  if(r.index<0)mtext(24,yy,"W",yellow);else if(heldid()==r.id&&g.heldslot==r.index)mtext(24,yy,"H",yellow);
  blitpart(itemart[r.id],8,0,0,36,yy,8,0);shorttext(48,yy,itemnames[r.id],23,color);ratio_right(300,yy,r.condition,r.cap,color);}
  RepairRow r=rows[repairchoice];box(20,160,280,1,0x7777aa);
  mtext(20,168,r.index<0?"WORN ARMOR":heldid()==r.id&&g.heldslot==r.index?"HELD GEAR":"INVENTORY GEAR",yellow);
  mtext(20,182,"COST:",white);if(cheats)mtext(68,182,"FREE",yellow);else{blitpart(itemart[r.material],8,0,0,68,182,8,0);mtext(80,182,"1",white);shorttext(96,182,itemnames[r.material],18,white);}
  mtext(20,194,"HAVE:",white);mnumber(68,194,itemcount(r.material),repaircan(r)?white:0xff9090);mtext(124,194,repaircan(r)?"A TO REPAIR":"NEED MATERIAL",repaircan(r)?yellow:0xff9090);}
 if(*msg)shorttext(20,210,msg,35,yellow);
}
static void catalogkey(int k,int a,int b,int x,int y){if(mode==6&&x&&repairstation()){repairchoice=0;mode=29;return;}if(mode==9&&k==8){int slot=0,id=catalogrow(catselection,&slot);if(id>=0&&itemcount(id)){int index=slotindex(id,slot),n=slotqty(itemcount(id),id,slot);if(dropitem(id,n,px+dx[g.dir]*10,py+dy[g.dir]*10,getcond(g.invwear,id,index))){invremove(id,index,n);notice("ITEM DROPPED");}else notice("DROP LIMIT");}return;}if(b||x||y){mode=0;return;}if(k==275||k==276){if(mode==6&&catalogstation==0&&!cheats)return;categoryshift(k==275?1:-1);choice=catselection=0;return;}if(mode==6){int n=filteredrecipecount(catalogstation);if(!n)return;if(choice>=n)choice=n-1;if(k==273)choice=(choice+n-1)%n;else if(k==274)choice=(choice+1)%n;else if(a){const OriginalRecipe*r=filteredrecipeat(catalogstation,choice);if(r&&originalcraft(r)){int id=r->result;switch(id){case I_WORKBENCH:case I_LOOM:case I_FURNACE:case I_OVEN:case I_ENCHANTER:case I_CHEST:case I_DYE_VAT:equipinstance(id,itemcount(id)-1);mode=0;break;default:break;}}}}else{int n=cataloglistcount();if(!n)return;if(catselection>=n)catselection=n-1;if(k==273)catselection=(catselection+n-1)%n;else if(k==274)catselection=(catselection+1)%n;else if(a){int slot=0,id=catalogrow(catselection,&slot);if(id==-1){int old=heldid();g.equip=HAND;g.active=0;g.heldslot=0;g.fishwait=0;if(old>=0)syncmirror(old);mode=0;}else if(id>=0&&itemcount(id)){if(consumable50(id)){consume50(id,slotindex(id,slot));}else{equipinstance(id,slotindex(id,slot));mode=0;notice("ITEM EQUIPPED");}}else notice("ITEM NOT OWNED");}}}
