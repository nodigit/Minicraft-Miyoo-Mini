/* Native partial adaptation of Minicraft Plus Revived. GPL-3.0. */
typedef unsigned int U; typedef unsigned short H; typedef unsigned char B;
typedef struct {short x,y; H w,h;} Rect; typedef struct Surface Surface;
typedef union {B type; struct {B type,which,state,pad,scan,pad2[3]; int sym;} key; U align[16];} Event;
extern int SDL_Init(U),SDL_PollEvent(Event*),SDL_ShowCursor(int),SDL_Flip(Surface*),SDL_UpperBlit(Surface*,Rect*,Surface*,Rect*); extern void SDL_Quit(void),SDL_Delay(U),SDL_FreeSurface(Surface*); extern U SDL_GetTicks(void); extern Surface *SDL_SetVideoMode(int,int,int,U),*SDL_CreateRGBSurfaceFrom(void*,int,int,int,int,U,U,U,U); extern char *SDL_GetError(void); extern long time(long*); extern int open(const char*,int,...),read(int,void*,U),write(int,const void*,U),close(int),rename(const char*,const char*),unlink(const char*);
#include "font.h"
#include "sprites.h"
#include "extra.h"
#include "menuart.h"
#include "combatart.h"
#define VIEW_H 240
#define PLAYER_SHIFT_Y 16
#define W 128
#define N (W*W)
enum {GRASS,TREE,ROCK,WATER,SAND,FLOOR,WALL,DIRT,SAPLING,WHEAT,DOWN,UP,IRON,COAL,TORCH,BENCH,FURNACE,OVEN,CROP,FLOWER,CACTUS,LAPIS,GOLDORE,GEMORE,ANVIL,LOOM,DYEVAT,ENCHANTER,FARM=28,HOLE,PATH,LAVA,POTATOCROP=90,CARROTCROP,TOMATOCROP,HEAVENCROP,HELLCROP};
#include "generator.h"
#include "terrain.h"
#include "carryart.h"
#include "oreart.h"
#include "farmart.h"
#include "catalogdata.h"
#include "endgameart.h"
#define CHESTMAX 64
#define DROPMAX 512
#define DEATHMAX 8
#define BAGCAP 40
#define CHESTCAP 27
#define WEARMAX 128
typedef struct {H id,index,value;} WearRecord;
typedef struct {int x,y,z,vx,vy,vz,life,age,depth,id,qty,condition,source;} Drop;
typedef struct {int x,y,depth,time,armor,armorhp,armorbuffer; H qty[ITEM_COUNT],dur[ITEM_COUNT]; WearRecord wear[WEARMAX];} DeathCache;
typedef struct {int pos,depth; H qty[ITEM_COUNT];} ChestStore;
typedef struct {U magic,rng; int x,y,dir,wood,stone,axe,pick,hp,food,seed,day,slx,sly; B map[N]; int depth,ore,coal,iron,wheat,bench,furnace,oven,sword,torches; B other[N],age[N],otherage[N]; int equip,stamina,slhp; B damage[N],otherdamage[N]; int loot[10],tools[25],res[13]; H catalog[ITEM_COUNT]; int active,armor,fishwait; ChestStore chests[CHESTMAX]; int hunger,hungerclock,healclock,starveclock,armorhp,armorbuffer,watercan; int hungerticks,hungersteps; H durability[ITEM_COUNT],chestdur[CHESTMAX][ITEM_COUNT]; int invcat,invsel,craftcat[8],craftsel[8]; int clothing; int effects[9], extrahealth; B layers[4][3][N]; int layersready,otherdepth; int bosshealth[2],bossx[2],bossy[2],bossdepth[2],bosswon[2]; int riding,boatsteps; int signpos[64], signdepth[64]; char signtext[64][49]; Drop drops[DROPMAX]; DeathCache deaths[DEATHMAX]; H invqty[ITEM_COUNT]; WearRecord invwear[WEARMAX],chestwear[CHESTMAX][WEARMAX]; int invready,heldslot; int spawnvalid,spawnx,spawny,bedpos; U questdone[3],questseen[3],questrewards; int questchests,questopened,questfinalpos,questapples; } World;
#include "questids39.h"
#define MOBMAX 50
#define NORMALMOBS 48
#define AMBIENTMOBS 36
typedef struct {int x,y,type,hp,maxhp,dir,walk,wait,phase,cool,fuse,sheared,shot,rest;int lvl,hurt,kx,ky,windup,burst,attackphase,phaseclock,dash,dashcool,attacklevel,nightspawn,movx,movy,avoid,axis,flee;} Mob;
static Mob mobs[MOBMAX]; static int mobclock;

typedef struct {int initialized,clock; Mob slots[MOBMAX];} MobLayer;
static MobLayer moblayers[6];
static World g; static U worldseed; static H invorder[ITEM_COUNT]; static H pixels[640*480]; static int mode=0,choice=0; static const char *msg=""; static int quit=0,cheats=0;static int cheatvisible,cheatseq;static U sleepstart;static int skin18,settingschoice,settingsreturn;

#define LOG_CAP 512
#define LOG_TEXT 128
static char loglines[LOG_CAP][LOG_TEXT], statusbuf[LOG_TEXT];
static int loghead,logcount,logscroll; static int logrepeat[LOG_CAP];
static U statusstart;
static int same_notice(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static void copy_notice(char*d,const char*s){int i=0;for(;i<LOG_TEXT-1&&s[i];i++){char c=s[i];d[i]=c>='a'&&c<='z'?c-32:c;}d[i]=0;}
static void log_add(const char*s){if(!*s)return;char normalized[LOG_TEXT];copy_notice(normalized,s);int count=1;for(int i=0;i<logcount;i++){int pos=(loghead+LOG_CAP-logcount+i)%LOG_CAP;if(!same_notice(loglines[pos],normalized))continue;count=logrepeat[pos]<999999999?logrepeat[pos]+1:999999999;for(int j=i;j+1<logcount;j++){int a=(loghead+LOG_CAP-logcount+j)%LOG_CAP,b=(a+1)%LOG_CAP;copy_notice(loglines[a],loglines[b]);logrepeat[a]=logrepeat[b];}loghead=(loghead+LOG_CAP-1)%LOG_CAP;logcount--;break;}copy_notice(loglines[loghead],normalized);logrepeat[loghead]=count;loghead=(loghead+1)%LOG_CAP;if(logcount<LOG_CAP)logcount++;}
static void notice(const char*s){if(!*s){msg="";return;}char normalized[LOG_TEXT];copy_notice(normalized,s);static const char*const quiet[]={"MOB HIT","NOTHING TO GATHER","MOB HIT YOU","BLOCK DAMAGED","MOB DEFEATED - LOOT DROPPED","GROUND CLEARED","GROUND DUG","RECIPE COMPLETE","ARMOR HIT","ARROW FIRED","ITEM EQUIPPED","ITEM PLACED","GROUND TILLED","PATH CREATED","CROP WATERED","FLOOR REMOVED","WALL REMOVED","FARMLAND REMOVED"};for(unsigned i=0;i<sizeof quiet/sizeof *quiet;i++)if(same_notice(normalized,quiet[i]))return;log_add(normalized);copy_notice(statusbuf,normalized);msg=statusbuf;statusstart=SDL_GetTicks();}
static void named_notice(const char*prefix,const char*name){char b[LOG_TEXT];int i=0;while(*prefix&&i<LOG_TEXT-1)b[i++]=*prefix++;while(*name&&i<LOG_TEXT-1)b[i++]=*name++;b[i]=0;notice(b);}
static void notice_expire(void){if(*msg&&SDL_GetTicks()-statusstart>=5000u)msg="";}
static void item_notice(int id,int n,const char*verb){char b[LOG_TEXT],rev[12];int j=0,k=0;for(;*verb&&j<LOG_TEXT-1;verb++)b[j++]=*verb;b[j++]=' ';do{rev[k++]='0'+n%10;n/=10;}while(n&&k<10);while(k)b[j++]=rev[--k];b[j++]='X';b[j++]=' ';for(const char*t=itemnames[id];*t&&j<LOG_TEXT-1;t++)b[j++]=*t;b[j]=0;notice(b);}

static void questevent(int i);
static int qseen(int i);
static void questcraft(int id);
static void trace(const char*s);
#include "audio15.h"
static void settingsload18(void){int a[5]={0,1,100,100,1};int f=open("settings-v21.dat",0),n=0;if(f<0)f=open("settings-v18.dat",0);if(f>=0){n=read(f,a,sizeof a);close(f);}if((n==8||n==16||n==20)&&a[0]>=0&&a[0]<4&&(a[1]==0||a[1]==1)){skin18=a[0]<2?a[0]:0;sfx_enabled=a[1];}if((n==16||n==20)&&a[2]>=0&&a[2]<=100&&a[3]>=0&&a[3]<=100){sfx_volume=a[2];music_volume=a[3];}music_enabled=n==20&&a[4]==0?0:1;}
static void settingssave18(void){int a[5]={skin18,sfx_enabled,sfx_volume,music_volume,music_enabled};int f=open("settings-v21.tmp",577,0644);if(f>=0){int n=write(f,a,sizeof a),c=close(f);if(n==sizeof a&&c==0)rename("settings-v21.tmp","settings-v21.dat");}}
static int titlechoice;
enum {P_SPEED,P_LIGHT,P_SWIM,P_ENERGY,P_REGEN,P_TIME,P_LAVA,P_SHIELD,P_HASTE};
static const int effectids[9]={I_SPEED_POTION,I_LIGHT_POTION,I_SWIM_POTION,I_ENERGY_POTION,I_REGEN_POTION,I_TIME_POTION,I_LAVA_POTION,I_SHIELD_POTION,I_HASTE_POTION};
static const int effectduration[9]={4200,6000,4800,8400,1800,1800,7200,5400,4800};
static void potion_notice(int id,const char *suffix){char b[LOG_TEXT];int n=0;const char *name=itemnames[id];while(*name&&n<LOG_TEXT-1)b[n++]=*name++;while(*suffix&&n<LOG_TEXT-1)b[n++]=*suffix++;b[n]=0;notice(b);}
static int speedphase;
static void potionstep(void){for(int i=0;i<9;i++)if(g.effects[i]>0){g.effects[i]--;if(i==P_REGEN&&(effectduration[i]-g.effects[i])%61==0&&g.hp<10+g.extrahealth)g.hp++;if(!g.effects[i]){if(i==P_SPEED)speedphase=0;potion_notice(effectids[i]," EXPIRED");}}}

static int maxhp(void){return 10+g.extrahealth;}
static void trace(const char*s){U n=0;while(s[n])n++;write(2,s,n);write(2,"\n",1);}
static U rnd(void){g.rng^=g.rng<<13;g.rng^=g.rng>>17;g.rng^=g.rng<<5;return g.rng;}
static int in(int x,int y){return x>=0&&x<W&&y>=0&&y<W;}
static int tile(int x,int y){return in(x,y)?g.map[y*W+x]:WATER;}
static int placewalk(int t);
static int doorindex(int t);
static int walk_tile(int t,int age,int depth){if(depth==5&&t==HOLE)return 0;return (doorindex(t)>=0?!!(age&128):placewalk(t))&&t!=TREE&&t!=ROCK&&t!=WATER&&t!=WALL&&t!=IRON&&t!=COAL&&t!=BENCH&&t!=FURNACE&&t!=OVEN&&t!=CACTUS&&t!=LAPIS&&t!=GOLDORE&&t!=GEMORE&&t!=ANVIL;}
static int walk(int x,int y){return in(x,y)&&walk_tile(g.map[y*W+x],g.age[y*W+x],g.depth);}

enum {HAND,AXE,PICK,WOOD_SWORD,ROCK_SWORD};
#include "toolsart.h"
static const char *toolnames[]={"WOOD AXE","WOOD PICK","WOOD SWRD","WOOD HOE","WOOD SHVL","ROCK AXE","ROCK PICK","ROCK SWRD","ROCK HOE","ROCK SHVL","IRON AXE","IRON PICK","IRON SWRD","IRON HOE","IRON SHVL","GOLD AXE","GOLD PICK","GOLD SWRD","GOLD HOE","GOLD SHVL","GEM AXE","GEM PICK","GEM SWRD","GEM HOE","GEM SHVL"};
static const char *resnames[]={"ANVIL","GOLD ORE","GOLD","GEM","LAPIS","SLIME","SAND","GLASS","APPLE","STEAK","COOKED PORK","STRING","PLANK"};
enum {R_ANVIL,R_GOLDORE,R_GOLD,R_GEM,R_LAPIS,R_SLIME,R_SAND,R_GLASS,R_APPLE,R_STEAK,R_PORK,R_STRING,R_PLANK};
static int toolidx(int e){return e==AXE?0:e==PICK?1:e==WOOD_SWORD?2:e==ROCK_SWORD?7:e>=5&&e<30?e-5:-1;}
static int toolkind(int e){int i=toolidx(e);return i<0?-1:i%5;}
static int tooltier(int e){int i=toolidx(e);return i<0?0:i/5;}
static int toolcount(int i){return i==0?g.axe:i==1?g.pick:i==2?!!(g.sword&1):i==7?!!(g.sword&2):g.tools[i];}
static int toolcode(int i){return i==0?AXE:i==1?PICK:i==2?WOOD_SWORD:i==7?ROCK_SWORD:i+5;}
#include "catalog.h"
#include "placedart.h"
#include "constructionart.h"
static int doorindex(int t){int id=placeditem(t);return id==I_WOOD_DOOR?0:id==I_STONE_DOOR?1:id==I_OBSIDIAN_DOOR?2:-1;}
static int wallindex(int t){int id=placeditem(t);return id==I_PLANK_WALL?0:id==I_STONE_WALL?1:id==I_OBSIDIAN_WALL?2:-1;}
static int fenceindex(int t){int id=placeditem(t);return id==I_WOOD_FENCE?0:id==I_STONE_FENCE?1:id==I_OBSIDIAN_FENCE?2:-1;}
static int px,py,walkdist,animtick,attacktime,attackdir,attackitem,regen; static int boatmoving;static int swimticks,exhausted;
/* Normal walking must NEVER be slowed by stamina exhaustion. B sprint is opt-in. */
static int heldsprint,sprintspent,sprintblocked,sprintphase;
#define SPRINT_STEP_RATIO 5 /* one extra pixel for every five normal land pixels */
#define SPRINT_COST_STEPS 60
typedef struct {int x,y,amount,life,depth,armor;} Hit; static Hit hits[16]; static int hitnext;
typedef struct {int x,y,vx,vy,life,depth,kind;} VisualParticle;
static VisualParticle effects18[96];static unsigned effectcursor;static U effectrng=0x14276311u;
static U visualrand(void){effectrng^=effectrng<<13;effectrng^=effectrng>>17;effectrng^=effectrng<<5;return effectrng;}
static void effectadd(int x,int y,int kind,int count){for(int i=0;i<count;i++){int n=effectcursor++%96;int vx=kind==0?0:(int)(visualrand()%129)-64,vy=kind==0?0:-32-(int)(visualrand()%96);effects18[n]=(VisualParticle){x*256,y*256,vx,vy,kind==0?10:kind==1?80:30,g.depth,kind};}}
static void effectstep(void){for(int i=0;i<96;i++){VisualParticle*p=&effects18[i];if(!p->life)continue;if(p->depth!=g.depth){p->life=0;continue;}p->life--;p->x+=p->vx;p->y+=p->vy;if(p->kind!=0)p->vy+=4;}}
static void hit(int x,int y,int amount){hits[hitnext]=(Hit){x,y,amount,36,g.depth,0};hitnext=(hitnext+1)&15;}
static int owned(int e){int i=toolidx(e);return e==HAND||(i>=0&&toolcount(i));}
static void survivalstep(void){if(++g.hungerticks>=30){g.hungerticks=0;g.hungerclock++;}if(g.stamina<10)g.hungerclock+=g.stamina?1:2;if(g.healclock)g.hungerclock+=3;if(g.hungerclock>=2800){g.hungerclock-=2800;if(g.hunger)g.hunger--;}if(g.hunger>5&&g.hp<maxhp()){int d=12-g.hunger;if(++g.healclock>20*d*d){g.healclock=0;g.hp++;}}else g.healclock=0;if(!g.hunger&&g.hp>3){if(++g.starveclock>=120){g.hp--;g.starveclock=0;notice("STARVING");}}else g.starveclock=0;}
static void farmtick21(void);
static void combatstep(void){effectstep();if(animtick%24==0){for(int i=0;i<9;i++)if(g.effects[i]){effectadd(px,py-4,3,1);break;}}potionstep();survivalstep();if(attacktime){attacktime--;if(g.effects[P_HASTE]&&attacktime)attacktime--;}for(int i=0;i<16;i++)if(hits[i].life)hits[i].life--;int swimming=tile(g.x,g.y)==WATER&&!g.riding&&!g.effects[P_SWIM];if(swimming||boatmoving){regen=10;}else{if(!g.stamina&&!exhausted){regen=40;exhausted=1;}if(regen>0)regen--;else if(g.stamina<10){g.stamina++;exhausted=0;regen=10;}}if(boatmoving>0)boatmoving--;}
static void combatreset(void){attacktime=regen=hitnext=boatmoving=swimticks=exhausted=sprintspent=sprintphase=speedphase=0;for(int i=0;i<16;i++)hits[i].life=0;for(int i=0;i<96;i++)effects18[i].life=0;}
static void syncpos(void){px=g.x*16+8;py=g.y*16+8;}
static void mobreset(void);
static void mobclearcombat(void);
static void mobrestore(void);
static void mobclearstairs(void);
static void mobsnapshot(void);
static void mobinitboss(int b);
static int moblayersvalid(void);
static void moblayersclear(void);
static void bossstore(void);
static void initlayers(void);
static void generate_structures16(void);
static void generate_stairs19(void);
static B* layerdata(int depth,int type);
/* Original maps are sampled at the origin. Only wholly oceanic fixed-size
   maps move to the first viable chunk-aligned area of the same noise world. */
static int origin20x,origin20y;
static void select_origin20(void){origin20x=origin20y=0;for(int y=0;y<W;y++)for(int x=0;x<W;x++)if(surface(x,y)!=WATER)return;
static const int offsets[]={256,512,1024,2048,4096,8192,16384};
for(int n=0;n<7;n++){int r=offsets[n];for(int i=0;i<8;i++){int ox=(i%3-1)*r,oy=(i/3-1)*r;if(i>=4){int j=i+1;ox=(j%3-1)*r;oy=(j/3-1)*r;}for(int y=8;y<W;y+=16)for(int x=8;x<W;x+=16){int t=surface(ox+x,oy+y);if(t==GRASS||t==TREE){origin20x=ox;origin20y=oy;return;}}}}}
static void questworldreset(void);
static void newworld(U initial){questworldreset();moblayersclear();for(int i=0;i<ITEM_COUNT;i++)invorder[i]=0;for(U i=0;i<sizeof g;i++)((B*)&g)[i]=0;g.magic=0x4d435033;g.rng=initial?initial:1;worldseed=g.rng;seed=g.rng;g.hp=10;g.hunger=10;g.food=3;g.invready=1;g.invqty[I_BREAD]=3;invorder[0]=I_BREAD+1;g.stamina=10;g.slhp=10;combatreset();
/* Direct origin (except a wholly oceanic crop), shared seed and coordinates. */
select_origin20();
for(int y=0;y<W;y++)for(int x=0;x<W;x++){int i=y*W+x,xx=x+origin20x,yy=y+origin20y;g.map[i]=surface(xx,yy);if(g.map[i]==TREE)g.age[i]=treevariant19(xx,yy);else if(g.map[i]==FLOWER)g.age[i]=flowervariant19(xx,yy);g.other[i]=cave(xx,yy);if(g.other[i]==ROCK&&rnd()%100<3)g.other[i]=COAL;}
/* Gold, gems and lava are generated in their own original cave layers. */
int dist=999999;g.x=g.y=W/2;for(int y=3;y<W-3;y++)for(int x=3;x<W-3;x++)if(g.map[y*W+x]==GRASS){int a=x-W/2,b=y-W/2,d=a*a+b*b;if(d<dist){dist=d;g.x=x;g.y=y;}}
/* Fixed-size safety fallback only where no viable starting clearing exists. */
if(dist==999999){for(int y=g.y-2;y<=g.y+2;y++)for(int x=g.x-2;x<=g.x+2;x++){g.map[y*W+x]=GRASS;g.age[y*W+x]=0;}}
int trees=0,rocks=0;for(int i=0;i<N;i++){trees+=g.map[i]==TREE;rocks+=g.map[i]==ROCK;}if(!trees)for(int a=-2;a<=2;a++){g.map[(g.y+2)*W+g.x+a]=TREE;g.age[(g.y+2)*W+g.x+a]=1;}if(!rocks){g.map[(g.y-2)*W+g.x]=ROCK;g.age[(g.y-2)*W+g.x]=0;}
g.slx=g.x;g.sly=g.y;g.spawnvalid=1;g.spawnx=g.x;g.spawny=g.y;syncpos();initlayers();if(dist==999999){int pos=g.y*W+g.x-2;g.map[pos]=DOWN;g.age[pos]=0;g.other[pos]=UP;g.other[pos-1]=DIRT;g.other[pos+1]=DIRT;g.other[pos-W]=DIRT;g.other[pos+W]=DIRT;}generate_stairs19();generate_structures16();for(int i=0;i<N;i++)if(layerdata(4,0)[i]==110)g.questchests++;mobreset();}
/* Tile collision uses the same inclusive +/-3 pixel footprint as move(). */
static int overlaps_tile(int x,int y,int cx,int cy){return cx+3>=x*16&&cx-3<x*16+16&&cy+3>=y*16&&cy-3<y*16+16;}
static int solidtile(int t){return doorindex(t)>=0||!placewalk(t)||t==TREE||t==ROCK||t==WATER||t==WALL||t==IRON||t==COAL||t==CACTUS||t==LAPIS||t==GOLDORE||t==GEMORE;}
static int recover_position(void){if(walk(g.x,g.y))return 1;int bx=-1,by=-1,best=2*W*W;for(int y=0;y<W;y++)for(int x=0;x<W;x++)if(walk(x,y)){int dx=x-g.x,dy=y-g.y,d=dx*dx+dy*dy;if(d<best){best=d;bx=x;by=y;}}if(bx<0)return 0;g.x=bx;g.y=by;notice("MOVED TO SAFE GROUND");return 1;}
#define SLOT_COUNT 16
#define SLOT_NAME 24
#define SLOT_MAGIC 0x4d435332u
/* Header is separate from unchanged v21 world payload. Fixed numeric filenames
   ensure user-visible names never become filesystem paths. */
typedef struct {U magic,version;char name[SLOT_NAME+1];B reserved[3];} SlotHeader;
static int slot_progress[SLOT_COUNT];
static int active_slot=-1,slot_exists[SLOT_COUNT],slot_valid[SLOT_COUNT],slot_old[SLOT_COUNT];
static char slot_names[SLOT_COUNT][SLOT_NAME+1];
static void slotpath(int slot,int temp,char *p){const char *prefix="world-slot-00.dat";int i=0;for(;prefix[i];i++)p[i]=prefix[i];p[i]=0;p[11]='0'+(slot+1)/10;p[12]='0'+(slot+1)%10;if(temp){p[14]='t';p[15]='m';p[16]='p';}}
static int namechar(int c){return (c>='A'&&c<='Z')||(c>='0'&&c<='9')||c==' '||c=='-'||c=='_';}
static int validname(const char *n){int nonblank=0;for(int i=0;i<=SLOT_NAME;i++){if(!n[i])return nonblank;if(i==SLOT_NAME||!namechar(n[i]))return 0;if(n[i]!=' ')nonblank=1;}return 0;}
static void namecopy(char *dst,const char *src){int i=0;for(;i<SLOT_NAME&&src[i];i++)dst[i]=src[i];for(;i<=SLOT_NAME;i++)dst[i]=0;}
static int same_name(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int slothead(int f,SlotHeader*h){return read(f,h,sizeof *h)==sizeof *h&&h->magic==SLOT_MAGIC&&h->version==53&&h->reserved[0]<=100&&validname(h->name);}
static void scanslots(void){for(int i=0;i<SLOT_COUNT;i++){char p[24];slotpath(i,0,p);int f=open(p,0);slot_exists[i]=f>=0;slot_valid[i]=slot_old[i]=0;namecopy(slot_names[i],"DAMAGED SAVE");if(f>=0){SlotHeader h;if(read(f,&h,sizeof h)==sizeof h&&h.magic==SLOT_MAGIC&&validname(h.name)){namecopy(slot_names[i],h.name);if(h.version==53&&h.reserved[0]<=100){slot_valid[i]=1;slot_progress[i]=h.reserved[0];}else if(h.version!=53)slot_old[i]=1;}close(f);}}}
/* Last successfully opened/saved world, independent of save payload. */
static int continue_available=-1;
static void rememberworld(int slot,const char *name){struct {int slot;char name[SLOT_NAME+1];} r={0};r.slot=slot;continue_available=slot;namecopy(r.name,name);int f=open("last-world.tmp",577,0644);if(f<0)return;int n=write(f,&r,sizeof r),c=close(f);if(n==sizeof r&&c==0&&rename("last-world.tmp","last-world.dat")==0)return;unlink("last-world.tmp");}
static int continueslot(void){struct {int slot;char name[SLOT_NAME+1];} r;int f=open("last-world.dat",0);if(f>=0){int n=read(f,&r,sizeof r);close(f);if(n==sizeof r&&r.slot>=0&&r.slot<SLOT_COUNT&&slot_valid[r.slot]&&validname(r.name)&&same_name(r.name,slot_names[r.slot]))return r.slot;}for(int i=0;i<SLOT_COUNT;i++)if(slot_valid[i])return i;return -1;}
static int saveslot(int slot,const char*name){if(slot<0||slot>=SLOT_COUNT||!validname(name))return 0;char p[24],tmp[24];slotpath(slot,0,p);slotpath(slot,1,tmp);SlotHeader h={SLOT_MAGIC,53,{0},{0}};int qn=0;for(int i=0;i<Q_COUNT;i++)qn+=(g.questdone[i/32]>>(i%32))&1;h.reserved[0]=(qn*100+Q_COUNT/2)/Q_COUNT;h.reserved[1]=Q_COUNT;namecopy(h.name,name);bossstore();mobsnapshot();inventory_sync_all();int f=open(tmp,577,0644);if(f<0)return 0;int ok=write(f,&h,sizeof h)==sizeof h;if(ok)ok=write(f,&g,sizeof g)==sizeof g;if(ok)ok=write(f,moblayers,sizeof moblayers)==sizeof moblayers;if(ok)ok=write(f,invorder,sizeof invorder)==sizeof invorder;if(ok)ok=write(f,&worldseed,sizeof worldseed)==sizeof worldseed;int c=close(f);if(ok&&c==0&&rename(tmp,p)==0){rememberworld(slot,name);return 1;}unlink(tmp);return 0;}
static int save(void){int ok=active_slot>=0&&saveslot(active_slot,slot_names[active_slot]);if(!ok&&active_slot>=0)notice("SAVE FAILED");return ok;}
static int loadfd(int f,int version){if(f<0)return 0;moblayersclear();for(U i=0;i<sizeof g;i++)((B*)&g)[i]=0;int n=read(f,&g,sizeof g);int mn=version>=48?read(f,moblayers,sizeof moblayers):0;for(int i=0;i<ITEM_COUNT;i++)invorder[i]=0;int on=version>=49?read(f,invorder,sizeof invorder):0;worldseed=0;int sn=version>=50?read(f,&worldseed,sizeof worldseed):0;B extra;int trailing=read(f,&extra,1);close(f);if(n!=sizeof g||trailing!=0||(version>=48&&(mn!=sizeof moblayers||!moblayersvalid()))||(version>=50&&sn!=sizeof worldseed)||(version>=49&&(on!=sizeof invorder||!invordervalid())))return 0;if((g.questdone[0]&~g.questseen[0])||(g.questdone[1]&~g.questseen[1])||(g.questdone[2]&~g.questseen[2])||g.questrewards>1||g.questchests<0||g.questchests>N||g.questopened<0||g.questopened>g.questchests||g.questfinalpos<0||g.questfinalpos>N||g.questapples<0||g.questapples>5)return 0;if(version<51){if(g.extrahealth<0||g.extrahealth>20||g.extrahealth%5||g.hp<0||g.hp>10+g.extrahealth)return 0;g.extrahealth=g.extrahealth/5*2;if(g.hp>maxhp())g.hp=maxhp();}else if(g.extrahealth<0||g.extrahealth>10||g.extrahealth%2)return 0;for(int i=0;i<9;i++)if(g.effects[i]<0||g.effects[i]>8400)return 0;g.catalog[I_POWER_GLOVE]=0;if(g.active==I_POWER_GLOVE+1)g.active=0;combatreset();for(int i=0;i<10;i++)if(g.loot[i]<0||g.loot[i]>9999)return 0;for(int i=0;i<25;i++)if(g.tools[i]<0||g.tools[i]>1)return 0;for(int i=0;i<13;i++)if(g.res[i]<0||g.res[i]>9999)return 0;if(n!=sizeof g||g.magic!=0x4d435033||!g.rng||!in(g.x,g.y)||!in(g.slx,g.sly)||g.dir<0||g.dir>3||g.hp<0||g.hp>maxhp()||g.wood<0||g.wood>9999||g.stone<0||g.stone>9999||g.food<0||g.food>9999||g.seed<0||g.seed>9999||g.axe<0||g.axe>1||g.pick<0||g.pick>1||g.day<0||g.day>1000000000)return 0;for(int i=0;i<N;i++)if(!validtile(g.map[i])||!validtile(g.other[i]))return 0;if(g.depth<0||g.depth>5)return 0;if(g.layersready!=1)return 0;if(g.otherdepth<0||g.otherdepth>5||g.otherdepth==g.depth)return 0;for(int d=0;d<6;d++)for(int i=0;i<N;i++)if(!validtile(layerdata(d,0)[i]))return 0;for(int i=0;i<ITEM_COUNT;i++)if(g.catalog[i]>9999)return 0;if(g.active<0||g.active>ITEM_COUNT||g.armor<0||g.armor>ITEM_COUNT||g.fishwait<0||g.fishwait>1800)return 0;if(g.active&&!itemcount(g.active-1))g.active=0;int *v[]={&g.ore,&g.coal,&g.iron,&g.wheat,&g.torches};for(int i=0;i<5;i++)if(*v[i]<0||*v[i]>9999)return 0;if(g.bench<0||g.bench>9999||g.furnace<0||g.furnace>9999||g.oven<0||g.oven>9999||g.sword<0||g.sword>3||g.stamina<0||g.stamina>10||g.slhp<0||g.slhp>10||g.equip<0||g.equip>=30||!owned(g.equip))return 0;for(int c=0;c<CHESTMAX;c++){ChestStore *z=&g.chests[c];for(int id=0;id<ITEM_COUNT;id++)if(!obtainableitem(id))z->qty[id]=0;if(!z->pos)continue;if(z->pos<1||z->pos>N||z->depth<0||z->depth>5)return 0;if(layerdata(z->depth,0)[z->pos-1]!=placefor(I_CHEST)&&layerdata(z->depth,0)[z->pos-1]!=112&&layerdata(z->depth,0)[z->pos-1]!=110)return 0;for(int i=0;i<ITEM_COUNT;i++)if(z->qty[i]>9999)return 0;for(int j=0;j<c;j++)if(g.chests[j].pos==z->pos&&g.chests[j].depth==z->depth)return 0;}if(g.hunger<0||g.hunger>10||g.watercan<0||g.watercan>1800||g.armorhp<0||g.armorhp>100||(g.armor&&g.armor!=I_LEATHER_ARMOR+1&&g.armor!=I_SNAKE_ARMOR+1&&g.armor!=I_IRON_ARMOR+1&&g.armor!=I_GOLD_ARMOR+1&&g.armor!=I_GEM_ARMOR+1)||g.armorbuffer<0||g.armorbuffer>6||g.hungerclock<0||g.hungerclock>2800||g.healclock<0||g.healclock>1000||g.starveclock<0||g.starveclock>120)return 0;for(int id=0;id<ITEM_COUNT;id++)if(g.durability[id]>maxdur(id))return 0;if(g.clothing<0||g.clothing>ITEM_COUNT||clothingcolor(wornclothes())==0xffffffffu)return 0;if(g.armor){if(!g.armorhp||g.armorhp>armorcap(g.armor-1)||g.armorbuffer>armorlevel(g.armor-1))return 0;}else {g.armorhp=0;g.armorbuffer=0;}if(g.riding<0||g.riding>1||g.boatsteps<0)return 0;for(int i=0;i<64;i++){if(g.signpos[i]<0||g.signpos[i]>N||g.signdepth[i]<0||g.signdepth[i]>5)return 0;g.signtext[i][48]=0;}for(int b=0;b<2;b++)if(g.bosshealth[b]<0||g.bosshealth[b]>(b?5000:2000)||g.bossdepth[b]<0||g.bossdepth[b]>5||g.bossx[b]<0||g.bossx[b]>=W*16||g.bossy[b]<0||g.bossy[b]>=W*16)return 0;for(int i=0;i<DROPMAX;i++){Drop*d=&g.drops[i];if(!d->qty)continue;if(d->qty<0||d->qty>9999||d->id<0||d->id>=ITEM_COUNT||!obtainableitem(d->id)||d->source<0||d->source>1||(d->source&&d->id!=I_SLIME)||d->condition<0||d->condition>conditioncap(d->id)||d->depth<0||d->depth>5||d->x<0||d->x>=W*4096||d->y<0||d->y>=W*4096||d->life<1||d->life>669||d->age<0||d->age>=d->life||d->z<0||d->z>65536||d->vx< -1000||d->vx>1000||d->vy< -1000||d->vy>1000||d->vz< -2000||d->vz>2000)return 0;}for(int i=0;i<DEATHMAX;i++){DeathCache*c=&g.deaths[i];if(!c->time)continue;if(c->time<0||c->time>18000||c->depth<0||c->depth>5||c->x<0||c->x>=W*16||c->y<0||c->y>=W*16||c->armor<0||c->armor>ITEM_COUNT||c->armorhp<0||c->armorhp>100||(c->armor&&(!armorcap(c->armor-1)||c->armorhp<1||c->armorhp>armorcap(c->armor-1))))return 0;for(int id=0;id<ITEM_COUNT;id++)if(c->qty[id]>9999||c->dur[id]>maxdur(id))return 0;for(int id=0;id<ITEM_COUNT;id++)if(!obtainableitem(id))c->qty[id]=0;}if(g.invready!=1)return 0;if(g.spawnvalid<0||g.spawnvalid>1||!in(g.spawnx,g.spawny)||g.bedpos<0||g.bedpos>N)return 0;for(int id=0;id<ITEM_COUNT;id++)if(g.invqty[id]>9999)return 0;for(int id=0;id<ITEM_COUNT;id++)if(!obtainableitem(id))g.invqty[id]=0;if(!wearvalid(g.invqty,g.invwear))return 0;for(int c=0;c<CHESTMAX;c++)if(g.chests[c].pos&&!wearvalid(g.chests[c].qty,g.chestwear[c]))return 0;for(int c=0;c<DEATHMAX;c++)if(g.deaths[c].time&&!wearvalid(g.deaths[c].qty,g.deaths[c].wear))return 0;if(g.heldslot<0||(heldid()>=0&&g.heldslot>=itemcount(heldid())))g.heldslot=0;if(g.active&&consumable50(g.active-1)){g.active=0;g.heldslot=0;g.fishwait=0;}inventory_sync_all();if(tile(g.x,g.y)!=WATER&&!recover_position())return 0;syncpos();mobrestore();if(!g.hp)mode=14;return 1;}
static int loadslot(int slot){char p[24];slotpath(slot,0,p);int f=open(p,0);SlotHeader h;if(f<0)return 0;if(!slothead(f,&h)){close(f);return 0;}int ok=loadfd(f,h.version);if(ok)questworldreset();return ok;}
static const int dx[]={0,0,-1,1},dy[]={1,-1,0,0};
static B* layerdata(int depth,int type){if(depth==g.depth)return type==0?g.map:type==1?g.age:g.damage;if(depth==g.otherdepth)return type==0?g.other:type==1?g.otherage:g.otherdamage;int i=depth-(depth>g.depth)-(depth>g.otherdepth);return g.layers[i][type];}
static void clearlanding(B*m,int pos,int ground){for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++)if(a||b)m[pos+a*W+b]=ground;}
static int extra_tile(int d,int x,int y){if(d==5){double v=ab(ns(x,y,2,0)-ns(x,y,2,1));return v<.15?HOLE:ns(x,y,2,3)<-.65?GEMORE:DIRT;}if(d==4){double v=ab(ns(x,y,3,0)-ns(x,y,3,1));if(v<.15)return placefor(I_OBSIDIAN_WALL);if(v<.18)return LAVA;int sel=(int)ab(ns(x,y,3,2)*9)%3;return sel==0?placefor(I_OBSIDIAN_BRICK):sel==1?placefor(I_RAW_OBSIDIAN):placefor(I_OBSIDIAN_BRICK);}double v=ab(ns(x,y,4,0)-ns(x,y,4,1)),m=ab(ab(ns(x,y,3,0)-ns(x,y,3,1))-ns(x,y,3,2)),n=ab(ab(ns(x,y,3,3)-ns(x,y,3,4))-ns(x,y,3,5)),w=ab(ab(ns(x,y,3,6)-ns(x,y,3,7))-ns(x,y,3,8));if(v>.25&&w<.45)return d==3?LAVA:WATER;if((v>.125&&m<.20)||n<.25)return DIRT;if(ns(x,y,3,9)>(d==2?.675:.7))return d==2?GOLDORE:GEMORE;if(ns(x,y,4,3)>(d==2?.825:.85))return LAPIS;return ROCK;}
static void initlayers(void){if(g.layersready)return;g.otherdepth=1-g.depth;U old=g.rng;for(int d=2;d<=5;d++){B*m=layerdata(d,0);for(int i=0;i<N;i++){int x=i%W,y=i/W;m[i]=extra_tile(d,x+origin20x,y+origin20y);}if(d==4){for(int y=-4;y<=4;y++)for(int x=-4;x<=4;x++){int edge=x==-4||x==4||y==-4||y==4;m[(W/2+y)*W+W/2+x]=edge?(x==0||y==0?placefor(I_OBSIDIAN_DOOR):placefor(I_OBSIDIAN_WALL)):placefor(I_OBSIDIAN_BRICK);}m[(W/2)*W+W/2]=111;}
if(d==5){int pos=W/2*W+W/2;clearlanding(m,pos,DIRT);m[pos]=DIRT;g.bosshealth[0]=2000;g.bossx[0]=W/2*16+8;g.bossy[0]=W/2*16+8;g.bossdepth[0]=5;}}
g.layersready=1;g.rng=old;}
static int absint(int);
static int stairs_clear19(int d,int pos){B*m=layerdata(d,0);int x=pos%W,y=pos/W;if(x<3||y<3||x>=W-3||y>=W-3)return 0;if(d==0&&absint(x-g.x)<10&&absint(y-g.y)<10)return 0;if((d==4||d==5)&&absint(x-W/2)<9&&absint(y-W/2)<9)return 0;for(int yy=y-15;yy<=y+15;yy++)for(int xx=x-15;xx<=x+15;xx++)if(in(xx,yy)){int q=m[yy*W+xx];if((q==UP||q==DOWN)&&((x-xx)*(x-xx)+(y-yy)*(y-yy)<225))return 0;if(absint(xx-x)<=1&&absint(yy-y)<=1&&((placeditem(q)>=0&&!(d==4&&(q==placefor(I_OBSIDIAN_WALL)||q==placefor(I_OBSIDIAN_BRICK)||q==placefor(I_RAW_OBSIDIAN))))||q==111||q==110||q==112))return 0;}return 1;}
static void pair_stairs19(int d,int dest,int pos,int fallback){B*a=layerdata(d,0),*b=layerdata(dest,0);if(fallback)clearlanding(a,pos,d==0?GRASS:DIRT);clearlanding(b,pos,dest==4?placefor(I_OBSIDIAN_BRICK):DIRT);a[pos]=DOWN;b[pos]=UP;for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){int z=pos+j*W+i;if(fallback||z==pos)layerdata(d,1)[z]=layerdata(d,2)[z]=0;layerdata(dest,1)[z]=layerdata(dest,2)[z]=0;}if(dest==0&&!fallback){for(int yy=-1;yy<=1;yy++)for(int xx=-1;xx<=1;xx++)if(xx||yy){b[pos+yy*W+xx]=ROCK;layerdata(dest,1)[pos+yy*W+xx]=128;}}}
static void generate_stairs19(void){U old=g.rng;int sources[]={5,0,1,2,3},targets[]={0,1,2,3,4};for(int k=0;k<5;k++){int d=sources[k],dest=targets[k],made=0;B*a=layerdata(d,0),*b=layerdata(dest,0);for(int i=0;i<N;i++)if(a[i]==DOWN&&b[i]==UP)made++;for(int x=3;x<W-3;x++)for(int y=3;y<W-3;y++){int pos=y*W+x,t=a[pos],rate=d==5?(t==DIRT?5:0):d==0?(t==ROCK?surface_stair_rate(x+origin20x,y+origin20y):0):t==ROCK?(d==1?30:d==2?25:20):0;if(!rate||rnd()%10000>=(U)rate||!stairs_clear19(d,pos)||!stairs_clear19(dest,pos))continue;pair_stairs19(d,dest,pos,0);made++;}
/* Guarantee a link only if original rolls plus safe separation left no link. */
if(!made){int best=-1,score=-1;for(int y=3;y<W-3;y++)for(int x=3;x<W-3;x++){int pos=y*W+x;if(!stairs_clear19(d,pos)||!stairs_clear19(dest,pos))continue;int t=a[pos],q=b[pos];int v=(t==(d==5?DIRT:ROCK)?8:0)+(q==DIRT||q==GRASS||q==ROCK?4:0);if(v>score){best=pos;score=v;}}if(best>=0)pair_stairs19(d,dest,best,1);}}
/* Add two surface-to-iron links after the ordinary generation pass so
   the other layer stair rolls are unchanged. Prefer dry, walkable land
   near the starting point, with the original separation on both layers. */
for(int extra=0;extra<2;extra++){B*a=layerdata(0,0);B*age=layerdata(0,1);int best=-1,score=2147483647;for(int y=3;y<W-3;y++)for(int x=3;x<W-3;x++){int pos=y*W+x,t=a[pos];if(t!=GRASS&&t!=DIRT&&t!=SAND&&t!=ROCK)continue;if(!stairs_clear19(0,pos)||!stairs_clear19(1,pos))continue;int dry=1,exit=0;for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){int z=pos+j*W+i,q=a[z];if(q==WATER||q==LAVA||q==HOLE)dry=0;if((i==0)!=(j==0))exit+=walk_tile(q,age[z],0);}if(!dry||!exit)continue;int dx=x-g.x,dy=y-g.y,v=dx*dx+dy*dy;if(v<score){score=v;best=pos;}}if(best>=0)pair_stairs19(0,1,best,1);}
g.rng=old;}

static B swapbuf[3][N];
static void changelevel(int target){if(target<0||target>5||target==g.depth)return;bossstore();if(g.riding){if(itemcount(I_BOAT)>=itemlimit(I_BOAT))return;itemgain(I_BOAT,1);g.riding=0;}mobsnapshot();int prev=g.depth,other=g.otherdepth;B*src[3]={g.map,g.age,g.damage};for(int t=0;t<3;t++)for(int i=0;i<N;i++)swapbuf[t][i]=src[t][i];if(target==other){for(int t=0;t<3;t++){B*b=layerdata(target,t);for(int i=0;i<N;i++){src[t][i]=b[i];b[i]=swapbuf[t][i];}}g.otherdepth=prev;g.depth=target;}else{ /* remap the four inactive slots using an external scratch copy */ static B copy[4][3][N];for(int d=0;d<6;d++)if(d!=prev&&d!=other){int k=d-(d>prev)-(d>other);for(int t=0;t<3;t++)for(int i=0;i<N;i++)copy[k][t][i]=g.layers[k][t][i];}int k=target-(target>prev)-(target>other);for(int t=0;t<3;t++)for(int i=0;i<N;i++)src[t][i]=copy[k][t][i];g.depth=target;for(int d=0;d<6;d++)if(d!=target&&d!=other){int old=d-(d>prev)-(d>other);for(int t=0;t<3;t++){B*b=layerdata(d,t);for(int i=0;i<N;i++)b[i]=d==prev?swapbuf[t][i]:copy[old][t][i];}}}combatreset();mobrestore();notice(g.depth==5?"SKY":g.depth==4?"DUNGEON":g.depth?"UNDERGROUND":"SURFACE");}
/* Inspect the destination without touching its terrain. Centering the 6px
   collision footprint prevents inheriting a boundary overlap from the source. */
static int stairground27(const B*m,const B*age,int d,int x,int y){if(!in(x,y))return 0;int i=y*W+x,t=m[i];return t!=LAVA&&t!=HOLE&&t!=WATER&&walk_tile(t,age[i],d);}
static int stairexit27(const B*m,const B*age,int d,int x,int y){for(int k=0;k<4;k++){int a=x+dx[k],b=y+dy[k];if(stairground27(m,age,d,a,b)&&m[b*W+a]!=UP&&m[b*W+a]!=DOWN)return 1;}return 0;}
static int stairlanding27(int target,int x,int y){const B*m=layerdata(target,0),*age=layerdata(target,1);if(stairground27(m,age,target,x,y)&&stairexit27(m,age,target,x,y))return y*W+x;int best=-1,dist=2*W*W;for(int b=0;b<W;b++)for(int a=0;a<W;a++){int i=b*W+a,t=m[i];if(t==UP||t==DOWN||!stairground27(m,age,target,a,b)||!stairexit27(m,age,target,a,b))continue;int dx=a-x,dy=b-y,v=dx*dx+dy*dy;if(v<dist){dist=v;best=i;}}return best;}
static void stairs(void){int from=g.depth;int t=tile(g.x,g.y);if(g.depth==3&&t==DOWN&&!g.bosswon[0]&&!cheats){notice("DEFEAT AIR WIZARD FIRST");return;}int target=t==UP?(g.depth==0?5:g.depth-1):t==DOWN?(g.depth==5?0:g.depth+1):(g.depth?g.depth==5?0:g.depth-1:1);int p=stairlanding27(target,g.x,g.y);if(p<0){notice("NO SAFE STAIR LANDING");return;}changelevel(target);if(g.depth==target){g.x=p%W;g.y=p/W;syncpos();mobclearstairs();g.fishwait=0;if(from==0&&target==1)questevent(Q_IRONCAVE);if(from==1&&target==2)questevent(Q_GOLDCAVE);if(from==2&&target==3)questevent(Q_GEMCAVE);if(target==0&&qseen(Q_GEMPICK))questevent(Q_RETURN);if(from==0&&target==5){questevent(Q_RETURN);questevent(Q_CLEAR);questevent(Q_SKY);}if(target==3&&g.bosswon[0])questevent(Q_BACKGEM);if(from==3&&target==4&&g.bosswon[0]){questevent(Q_FINDDUN);questevent(Q_SEAL);questevent(Q_DUN);}}}
static int playerwalk(int x,int y){if(g.depth==5&&tile(x,y)==HOLE)return cheats&&in(x,y);return walk(x,y)||(in(x,y)&&tile(x,y)==WATER);}
static void moveone(int d){g.dir=d;if(g.riding&&!g.stamina&&!g.effects[P_ENERGY])return;if(g.riding&&tile(g.x,g.y)!=WATER&&(animtick%4))return;int nx=px+dx[d],ny=py+dy[d];if(nx<3||ny<3||nx>=W*16-3||ny>=W*16-3)return;if(!playerwalk((nx-3)/16,(ny-3)/16)||!playerwalk((nx+3)/16,(ny-3)/16)||!playerwalk((nx-3)/16,(ny+3)/16)||!playerwalk((nx+3)/16,(ny+3)/16))return;int oldx=g.x,oldy=g.y;g.fishwait=0;px=nx;py=ny;g.x=px/16;g.y=py/16;walkdist=(walkdist+1)&15;if(g.riding)boatmoving=2;if(g.riding&&!(++g.boatsteps%45)&&!g.effects[P_ENERGY]&&g.stamina)g.stamina--;if((oldx!=g.x||oldy!=g.y)&&(tile(g.x,g.y)==DOWN||tile(g.x,g.y)==UP))stairs();}
static int sprintland(void){int t=tile(g.x,g.y);return !g.riding&&t!=WATER&&t!=LAVA;}
static void move(int d){
 int x=px,y=py,depth=g.depth;
 int sprint=heldsprint&&!sprintblocked&&sprintland()&&(g.stamina||g.effects[P_ENERGY]);
 if(heldsprint&&!g.stamina&&!g.effects[P_ENERGY])sprintblocked=1;
 moveone(d);
 /* Speed potion: one extra pixel per two successful normal steps (1.5x). */
 if(!g.effects[P_SPEED])speedphase=0;
 else if(!g.riding&&g.depth==depth&&(x!=px||y!=py)){
  if(++speedphase>=2){speedphase=0;moveone(d);}
 }
 /* Keep ordinary movement independent of stamina. B adds 20% to actual
    land movement (including the speed potion), using integer pixel credit.
    At most one bonus step per update; never bypass collision or stairs. */
 if(sprint&&g.depth==depth&&sprintland()&&(x!=px||y!=py)){
  int moved=(px>x?px-x:x-px)+(py>y?py-y:y-py);
  sprintphase+=moved;
  if(sprintphase>=SPRINT_STEP_RATIO){
   sprintphase-=SPRINT_STEP_RATIO;
   int t=tile((px+dx[d])/16,(py+dy[d])/16);
   if(t!=WATER&&t!=LAVA&&t!=UP&&t!=DOWN)moveone(d);
  }
  if(!g.effects[P_ENERGY]){
   if(regen<10)regen=10;
   if(++sprintspent>=SPRINT_COST_STEPS){sprintspent=0;if(g.stamina)g.stamina--;if(!g.stamina)sprintblocked=1;}
  }
 }
 if((x!=px||y!=py)&&++g.hungersteps>=3){g.hungersteps=0;g.hungerclock++;}
}

#include "drops15.h"
static int handheld50(int id){return id>=0&&(itemtool(id)>=0||maxdur(id)>0||fishlevel(id)>=0||id==I_WATERING_CAN);} 
static int worlddropallowed(void){int id=g.active-1;return g.equip==HAND&&id>=0&&id<ITEM_COUNT&&itemcount(id)>0&&!handheld50(id);}
static int blockhp(int t){if(wallindex(t)>=0)return 100;switch(t){case TREE:return 20;case ROCK:return 50;case IRON:case COAL:case LAPIS:case GOLDORE:case GEMORE:return 36;case WALL:return 100;case CACTUS:return 10;default:return 0;}}
#include "mobs.h"
#include "furniture.h"
static void swimstep(void){if(tile(g.x,g.y)==WATER&&!g.riding){if(++swimticks>=60){swimticks=0;if(!g.effects[P_SWIM]){if(g.stamina){if(!g.effects[P_ENERGY])g.stamina--;}else hurtplayer(1);}}if(animtick%16==0)effectadd(px,py+4,1,1);}else swimticks=0;}
#include "structures16.h"
#include "quests39.h"
#include "catalogworld.h"
static int weapon_damage37(int kind,int tier,int active){int dmg=1+rnd()%2;if(kind==2)dmg+=3*(tier+1)+rnd()%(2+tier*tier);else if(kind==0)dmg+=2*(tier+1)+rnd()%4;else if(kind==1)dmg+=tier+1+rnd()%2;else if(kind>=0)dmg++;if(active)dmg+=catalogdamage(active-1);return dmg;}
static int attack_roll37(int kind,int tier,int active,int first){int found=0;for(int i=0;i<MOBMAX;i++){Mob*m=&mobs[i];if(m->hp>0&&melee_overlap21(m->x,m->y,g.dir)){mobhurt(m,found?weapon_damage37(kind,tier,active):first,g.dir,0);found=1;}}return found;}
static void tilecost21(int tier){if(!g.effects[P_ENERGY]){int cost=4-tier;if(cost>g.stamina)cost=g.stamina;g.stamina-=cost;}}
static void targettile44(int *tx,int *ty){int x=(px+dx[g.dir]*12)/16,y=(py+dy[g.dir]*12)/16;if(x==g.x&&y==g.y){x+=dx[g.dir];y+=dy[g.dir];}*tx=x;*ty=y;}
static void gather(void){if(attacktime)return;if(g.active&&specialuse(g.active-1))return;if(g.active&&(armorlevel(g.active-1)||clothingcolor(g.active-1)!=0xffffffffu)){cataloguse(g.x,g.y);return;}int x,y;targettile44(&x,&y);if(!in(x,y))return;int idx=y*W+x;B*t=&g.map[idx];if(*t==TORCH){notice("B TO RECOVER TORCH");return;}if(*t==111){questevent(Q_STATUE);if(g.damage[idx]<2){g.damage[idx]++;notice("STATUE STIRS");}else if(!g.bosshealth[1]){g.bossdepth[1]=4;g.bosshealth[1]=5000;g.bossx[1]=x*16+8;g.bossy[1]=y*16+8;*t=placefor(I_OBSIDIAN_BRICK);g.damage[idx]=0;mobinitboss(1);questevent(Q_AWAKEN);notice("OBSIDIAN KNIGHT AWAKENS");}return;}if(g.depth==5&&*t==DIRT&&toolkind(g.equip)==4){if(overlaps_tile(x,y,px,py)||(!g.effects[P_ENERGY]&&g.stamina<5)){notice("NEED SPACE AND STAMINA");return;}if(!g.effects[P_ENERGY])g.stamina-=5;wearitem(heldid());soundplay(S_MONSTERHURT);*t=HOLE;rewarddrop(I_CLOUD,1+rnd()%3,x*16+8,y*16+8);notice("CLOUD DROPPED");return;}if(furnitureuse(x,y))return;if(cataloguse(x,y))return;if(stationtype(*t)){notice("Y TO USE STATION");return;}if(!g.stamina&&!g.effects[P_ENERGY]){notice("OUT OF STAMINA");return;}if(!g.effects[P_ENERGY])g.stamina--;regen=10;attacktime=10;attackdir=g.dir;attackitem=g.equip;int kind=toolkind(g.equip),tier=tooltier(g.equip),dmg=weapon_damage37(kind,tier,g.active);if(attack_roll37(kind,tier,g.active,dmg)){wearitem(heldid());return;}if(kind==4&&(*t==FARM||cropkind(*t))){int cost=4-tier;if(cost<0)cost=0;if(!g.effects[P_ENERGY]&&g.stamina+1<cost){g.stamina++;notice("NEED STAMINA");return;}if(!g.effects[P_ENERGY])g.stamina+=1-cost;*t=DIRT;g.age[idx]=g.damage[idx]=0;wearitem(heldid());soundplay(S_MONSTERHURT);notice("FARMLAND REMOVED");return;}if(*t>=POTATOCROP&&*t<=HELLCROP){soundplay(S_MONSTERHURT);int id=cropitem(*t);if(cropstage37(idx)==7){rewarddrop(id,2+rnd()%3,x*16+8,y*16+8);if(*t==TOMATOCROP)rewarddrop(I_TOMATO_SEEDS,1,x*16+8,y*16+8);notice("CROP HARVESTED");}else {rewarddrop(*t==TOMATOCROP?I_TOMATO_SEEDS:id,1,x*16+8,y*16+8);notice("CROP UPROOTED");}*t=FARM;g.age[idx]=g.damage[idx]&7;g.damage[idx]=0;return;}if(*t==FLOOR||constructionfloor(*t)||(*t>=PLACEBASE+38&&*t<=PLACEBASE+53)){int old=*t,id=old==FLOOR?I_PLANK:placeditem(old),wood=old==FLOOR||old==placefor(I_PLANK)||old==placefor(I_ORNATE_WOOD),cloth=old>=PLACEBASE+38&&old<=PLACEBASE+53;if(kind==(wood?0:1)||(cloth&&kind==4)){int cost=4-tier;if(cost<0)cost=0;if(!g.effects[P_ENERGY]&&g.stamina+1<cost){g.stamina++;notice("NEED STAMINA");return;}if(!dropitem(id,1,x*16+8,y*16+8,0)&&!itemgain(id,1)){notice("NO ROOM FOR DROP");return;}if(!g.effects[P_ENERGY])g.stamina+=1-cost;if(cloth||id==I_RAW_OBSIDIAN)restorebase(idx);else{*t=g.depth==5?DIRT:HOLE;g.age[idx]=g.damage[idx]=0;}wearitem(heldid());effectadd(x*16+8,y*16+8,0,1);soundplay(S_MONSTERHURT);notice("FLOOR REMOVED");}else notice("USE CORRECT TOOL");return;}if(*t>=PLACEBASE){notice("USE CORRECT TOOL");return;}if(kind==3&&(*t==DIRT||*t==GRASS)){questevent(Q_TILL);tilecost21(tier);if(*t==GRASS){int r=rnd()%20;if(r<5)rewarddrop(r==0?I_CARROT:r==1?I_TOMATO_SEEDS:r==2?I_HEAVENLY_BERRIES:r==3?I_HELLISH_BERRIES:I_WHEAT_SEEDS,1,x*16+8,y*16+8);}*t=FARM;g.age[idx]=0;g.damage[idx]=0;wearitem(heldid());effectadd(x*16+8,y*16+8,0,1);soundplay(S_MONSTERHURT);notice("GROUND TILLED");return;}if(kind==1&&*t==GRASS){tilecost21(tier);*t=PATH;g.age[idx]=0;wearitem(heldid());effectadd(x*16+8,y*16+8,0,1);soundplay(S_MONSTERHURT);notice("PATH CREATED");return;}if(kind==4&&(*t==DIRT||*t==PATH||*t==FARM||*t==GRASS||*t==SAND)){tilecost21(tier);int old=*t;*t=(old==GRASS||old==FARM)?DIRT:HOLE;g.age[idx]=0;if(old==SAND)rewarddrop(I_SAND,1,x*16+8,y*16+8);else if(old!=GRASS&&old!=FARM)rewarddrop(I_DIRT,1,x*16+8,y*16+8);wearitem(heldid());effectadd(x*16+8,y*16+8,0,1);soundplay(S_MONSTERHURT);notice("GROUND DUG");return;}
int hp=blockhp(*t);if(hp){int old=*t;if(old==ROCK&&g.depth==0&&g.age[idx]==128){if(kind!=1||tier<4){notice("NEED GEM PICKAXE");return;}if(!g.effects[P_ENERGY]&&!g.stamina){g.stamina++;notice("NEED STAMINA");return;}hp=200;}if((old==TREE&&kind==0)||(kind==1&&(old==ROCK||old==IRON||old==COAL||old==LAPIS||old==GOLDORE||old==GEMORE))){int cost=(kind==1?(old==ROCK?5:6):4)-tier;if(cost>g.stamina)cost=g.stamina;if(cost>0&&!g.effects[P_ENERGY])g.stamina-=cost;}if(old==TREE&&kind==0)dmg=10+tier*5+(rnd()%5);else if((old==ROCK||old==IRON||old==COAL||old==LAPIS||old==GOLDORE||old==GEMORE)&&kind==1&&tier>=(old==GEMORE?2:old==GOLDORE?1:0))dmg=10+tier*5+(rnd()%5);else if(old==IRON||old==COAL||old==LAPIS||old==GOLDORE||old==GEMORE||old==WALL){if(old==WALL&&kind==0)dmg=10+tier*5+(rnd()%5);else dmg=0;}hit(x*16+8,y*16+8,dmg);if(!dmg){notice("EQUIP CORRECT TOOL");return;}effectadd(x*16+8,y*16+8,0,1);effectadd(x*16+8,y*16+8,2,3);soundplay(S_MONSTERHURT);wearitem(heldid());int total=g.damage[idx]+dmg;if(total<hp){g.damage[idx]=total;notice("BLOCK DAMAGED");return;}g.damage[idx]=0;switch(old){case TREE:if(rnd()%4==0)rewarddrop(I_APPLE,1,x*16+8,y*16+8);rewarddrop(I_WOOD,kind==0?3:1+(rnd()%3),x*16+8,y*16+8);rewarddrop(I_ACORN,1,x*16+8,y*16+8);*t=GRASS;g.age[idx]=0;notice("WOOD DROPPED");break;case LAPIS:rewarddrop(I_LAPIS,2,x*16+8,y*16+8);*t=DIRT;notice("LAPIS DROPPED");break;case GOLDORE:if(g.depth==2)questevent(Q_GOLDORE);rewarddrop(I_GOLD_ORE,1+(rnd()%4==0),x*16+8,y*16+8);*t=DIRT;notice("GOLD ORE DROPPED");break;case GEMORE:if(g.depth==3)questevent(Q_GEM);rewarddrop(g.depth==5?I_CLOUD_ORE:I_GEM,1+(rnd()%4==0),x*16+8,y*16+8);*t=DIRT;notice(g.depth==5?"CLOUD ORE DROPPED":"GEM DROPPED");break;case ROCK:if(kind==1)questevent(Q_STONE);if(g.depth==0&&g.age[idx]==128){questevent(Q_CLEAR);g.age[idx]=0;}if(kind==1&&rnd()%3==0)rewarddrop(I_COAL,1,x*16+8,y*16+8);rewarddrop(I_STONE,2,x*16+8,y*16+8);*t=DIRT;notice("STONE DROPPED");break;case IRON:case COAL:if(old==IRON&&g.depth==1)questevent(Q_IRONORE);rewarddrop(old==IRON?I_IRON_ORE:I_COAL,old==IRON?1+(rnd()%4==0):2+(rnd()%4!=0),x*16+8,y*16+8);*t=DIRT;notice(old==IRON?"IRON ORE DROPPED":"COAL DROPPED");break;case WALL:rewarddrop(I_WOOD,1,x*16+8,y*16+8);*t=GRASS;notice("WALL REMOVED");break;default:*t=SAND;rewarddrop(I_CACTUS,2+rnd()%3,x*16+8,y*16+8);notice("CACTUS DROPPED");}return;}
 switch(*t){case SAND:if(kind==4){soundplay(S_MONSTERHURT);rewarddrop(I_SAND,1,x*16+8,y*16+8);*t=DIRT;notice("SAND DROPPED");}break;case FLOWER:{int id=flowerid(x,y);soundplay(S_MONSTERHURT);rewarddrop(id,1,x*16+8,y*16+8);*t=GRASS;g.age[idx]=0;item_notice(id,1,"DROPPED");break;}case WHEAT:questevent(Q_WHARV);soundplay(S_MONSTERHURT);rewarddrop(I_WHEAT,2+rnd()%3,x*16+8,y*16+8);rewarddrop(I_WHEAT_SEEDS,1,x*16+8,y*16+8);*t=FARM;g.age[idx]=g.damage[idx]&7;g.damage[idx]=0;notice("WHEAT HARVESTED");break;case CROP:soundplay(S_MONSTERHURT);rewarddrop(I_WHEAT_SEEDS,1,x*16+8,y*16+8);*t=FARM;g.age[idx]=g.damage[idx]&7;g.damage[idx]=0;notice("CROP UPROOTED");break;case GRASS:soundplay(S_MONSTERHURT);if(kind==3){*t=DIRT;notice("GROUND TILLED");}else{*t=DIRT;int drop=rnd()%20;rewarddrop(drop==0?I_CARROT:drop==1?I_TOMATO_SEEDS:drop==2?I_HEAVENLY_BERRIES:drop==3?I_HELLISH_BERRIES:drop<8?I_GRASS_SEEDS:I_WHEAT_SEEDS,1,x*16+8,y*16+8);notice("GROUND CLEARED");}break;default:notice("NOTHING TO GATHER");}}
static int near(int t){for(int y=g.y-1;y<=g.y+1;y++)for(int x=g.x-1;x<=g.x+1;x++)if(tile(x,y)==t)return 1;return 0;}
static int waternear(int idx){int x=idx%W,y=idx/W;for(int yy=y-4;yy<=y+4;yy++)for(int xx=x-4;xx<=x+4;xx++)if(in(xx,yy)&&tile(xx,yy)==WATER)return 1;return 0;}
/* Java CropTile growth points; compact v20 age and fertilizer representations retained. */
static float farm_points21(int x,int y,int t,int wet){float points=wet?4.0f:2.0f;int cardinal=0,diagonal=0;for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){if((!dx&&!dy)||!in(x+dx,y+dy))continue;int j=(y+dy)*W+x+dx,other=g.map[j];if(other==FARM||cropkind(other)){int moisture=other==FARM?g.age[j]&7:g.damage[j]&7;points+=moisture?0.75f:0.25f;}if(other==t||((t==CROP||t==WHEAT)&&(other==CROP||other==WHEAT))){if(dx&&dy)diagonal++;else cardinal++;}}if(cardinal==4&&diagonal==4)points*=0.5f;else{if(cardinal==4)points*=0.75f;if(cardinal>=3)points*=0.85f;if(diagonal>=2)points*=0.9f;for(int i=0;i<diagonal;i++)points*=0.98125f;}return points;}
static void farmstep(int j){int t=g.map[j];if(t!=FARM&&!cropkind(t))return;int wet=t==FARM?g.age[j]&7:g.damage[j]&7;int near=waternear(j);if(near&&wet<7&&rnd()%10==0)wet++;else if(!near&&wet&&rnd()%10==0)wet--;else if(t==FARM&&!near&&!wet&&rnd()%80==0){g.map[j]=DIRT;g.age[j]=g.damage[j]=0;return;}if(t==FARM){g.age[j]=wet;return;}int f=cropfert37(j),stage=cropstage37(j);if(stage<7){float points=farm_points21(j%W,j/W,t,wet);if(rnd()%((int)(100.0f/points)+1)<(U)(f/30+1))stage++;}if(t==CROP&&stage==7)g.map[j]=WHEAT;if(f)f--;cropset37(j,stage,wet,f);}

/* Native pacing: Java crop growth/hydration rules, one batch per eight gameplay frames. Dry bare soil reverts at 1/80 per visit. */
/* Saplings use the Java age rule with the slower v0.42 nearby tile
   cadence, so they cannot mature instantly or age across the whole map. */
static void saplingstep43(int j){if(g.map[j]!=SAPLING)return;if(g.age[j]<110){g.age[j]++;return;}if(!occupied(j%W,j/W)){g.map[j]=TREE;g.age[j]=g.damage[j]=0;}}
static void farmtick21(void){if(animtick&7)return;for(int q=0;q<10;q++){int xx=(px+(int)(rnd()%128)-64)>>4,yy=(py+(int)(rnd()%128)-64)>>4;if(in(xx,yy)){int j=yy*W+xx;if(g.map[j]==SAPLING)saplingstep43(j);else farmstep(j);}}}
/* Milliseconds converted to integer 1/1000-tick units. Keep fractional
   remainder, bound work after stalls, and tolerate SDL tick wraparound. */
static int clockadvance43(U *fraction,U elapsed){if(elapsed>250)elapsed=250;U total=*fraction+elapsed*60u;int n=total/1000u;*fraction=total%1000u;return n>8?8:n;}
static int worlddue43(int *phase){if(++*phase<15)return 0;*phase=0;return 1;}
static void tick(void){furnituretick();if(tile(g.x,g.y)==LAVA&&!g.effects[P_LAVA])hurtplayer(2);if(g.day<1000000000)g.day++;int i=rnd()%N;for(int q=0;q<32;q++){int z=q?rnd()%N:i,t=g.map[z];if(t!=LAVA&&t!=WATER)continue;for(int d=0;d<4;d++){int xx=z%W+dx[d],yy=z/W+dy[d];if(!in(xx,yy))continue;int j=yy*W+xx;if(t==WATER&&g.map[j]==LAVA){g.map[j]=placefor(I_RAW_OBSIDIAN);g.age[j]=0;}else if(g.map[j]==HOLE&&rnd()%4==0&&!occupied(xx,yy)){g.map[j]=t;g.age[j]=0;}}}}
static H rgb(U c){return ((c>>19)&31)<<11|((c>>10)&63)<<5|((c>>3)&31);}
static void pixel(int x,int y,H c){if((U)x>=320||(U)y>=240)return;int p=y*1280+x*2;pixels[p]=pixels[p+1]=pixels[p+640]=pixels[p+641]=c;}
static void box(int x,int y,int w,int h,U c){int x1=x+w,y1=y+h;if(x<0)x=0;if(y<0)y=0;if(x1>320)x1=320;if(y1>240)y1=240;H v=rgb(c);for(int j=y;j<y1;j++){H *row=pixels+j*1280;for(int i=x*2;i<x1*2;i++)row[i]=row[i+640]=v;}}
/* Clip once per sprite, not once per source pixel. Retain the exact RGB565 output. */
static void blitpart(const H *a,int stride,int sx,int sy,int x,int y,int n,int flip){
 int l=x<0?-x:0,t=y<0?-y:0,r=x+n>320?320-x:n,b=y+n>240?240-y:n;
 if(l>=r||t>=b)return;
 for(int j=t;j<b;j++){const H *src=a+(sy+j)*stride+sx;H *dst=pixels+(y+j)*1280+(x+l)*2;
  if(!flip){for(int i=l;i<r;i++,dst+=2){H c=src[i];if(c!=0xf81f)dst[0]=dst[1]=dst[640]=dst[641]=c;}}
  else {for(int i=l;i<r;i++,dst+=2){H c=src[n-1-i];if(c!=0xf81f)dst[0]=dst[1]=dst[640]=dst[641]=c;}}
 }}
static void sprite(int x,int y,int n,int flip){blitpart(sprites[n],16,0,0,x,y,16,flip);}
static int visualtile(int x,int y){int t=tile(x,y);if(in(x,y)&&placeditem(t)>=0&&(furnitureitem(placeditem(t))||placeditem(t)==I_SIGN||fenceindex(t)>=0)){return baseat(y*W+x);}return t;}
static int connects(int t,int q){if(t==GRASS)return q==GRASS||q==TREE||q==FLOWER||q==SAPLING; if(t==SAND)return q==SAND||q==CACTUS||q==LAVA;if(t==ROCK)return q==ROCK;return q==WATER||q==LAVA;}
#include "skin18art.h"
static const H *skinframe(int carry,int f){return skin18?skinart18[skin18-1][carry][f]:carry?carryframes[f]:walkframes[f];}
/* v0.29: display compensation for Paul's almost-black hair. Keep the original
   skin arrays, dark outlines, eyes and skin tone intact. Masks cover only hair. */
static const H hairmask29[2][4][8]={
 {{0,0,0x03c0,0x07e0,0x07e0,0,0,0},
  {0,0,0x03c0,0x07e0,0x07e0,0x07f0,0x03c0,0},
  {0,0,0x03c0,0x07e0,0x01e0,0x00e0,0x0020,0},
  {0,0,0x03c0,0x07e0,0x01e0,0x00e0,0x0020,0}},
 {{0,0,0x03c0,0x07e0,0x07e0,0,0,0},
  {0,0,0x03c0,0x07e0,0x07e0,0x07e0,0x03c0,0},
  {0,0x0180,0x0060,0x0060,0x0060,0x0060,0x0060,0},
  {0,0x0180,0x0060,0x0060,0x0060,0x0060,0x0060,0}}
};
static U armorcloth29(int id){switch(id){
 case I_LEATHER_ARMOR:return 0x836c6c; case I_SNAKE_ARMOR:return 0x327732;
 case I_IRON_ARMOR:return 0xc6c6c6; case I_GOLD_ARMOR:return 0xeaee57;
 case I_GEM_ARMOR:return 0x773a99; default:return 0xffffffffu;}}
static U playershirt29(void){U armor= g.armor&&g.armorhp>0 ? armorcloth29(g.armor-1):0xffffffffu;
 if(armor!=0xffffffffu)return armor;
 /* Original regular clothes are #333300 (dark olive). Lift only that color
    for the small LCD; dyed clothes keep the original Java values. */
 return wornclothes()==I_REG_CLOTHES?0x535329:clothingcolor(wornclothes());}
/* Material details are clipped to the original shirt fill, never to the
   outline, face, cape, or transparent pixels. Coordinates are sprite-local
   so the details mirror with the existing walking/carrying artwork. */
static int armorfill30(H c,int skin){
 (void)skin;return c==0xffff;
}
static H armordetail30(int id,int x,int y,H base){
 if(y<9)return base; /* raised sleeves stay plain */
 switch(id){
 case I_LEATHER_ARMOR: /* stitched seams */
  if(x==7&&(y&1))return rgb(0xc0a38f);
  if(y==11&&(x&1)==0)return rgb(0x594342);break;
 case I_SNAKE_ARMOR: /* staggered scales */
  if(((x+(y&1)*2)&3)==0)return rgb(0x69a94b);
  if(((x+(y&1)*2)&3)==2)return rgb(0x205522);break;
 case I_IRON_ARMOR: /* horizontal plate joints and rivets */
  if(y==10||y==13)return rgb(0x858d95);
  if(y==9||((x&3)==0&&y==11))return rgb(0xe5eaf0);break;
 case I_GOLD_ARMOR: /* engraved trim and studs */
  if(y==9||y==12)return rgb(0xfff3a0);
  if((x&3)==1&&y==10)return rgb(0xb58a24);break;
 case I_GEM_ARMOR: /* bright facets and dark crystal seams */
  if(((x+y)&3)==0)return rgb(0xc59de8);
  if(((x-y)&3)==1)return rgb(0x4c286b);break;
 }
 return base;
}
static void drawskin29(const H *a,int flip,int x,int y,int rows,H shirt){
 const H *mask=0;
 for(int f=0;f<4;f++){if(a==walkframes[f])mask=hairmask29[0][f];if(a==carryframes[f])mask=hairmask29[1][f];}
 for(int j=0;j<rows;j++)for(int i=0;i<16;i++){
  int sx=flip?15-i:i;H c=a[j*16+sx];if(c==0xf81f)continue;
  if(g.armor&&g.armorhp>0&&armorfill30(c,skin18))c=armordetail30(g.armor-1,sx,j,shirt);
  else if(c==0xffff)c=shirt;
  else if(mask&&j<8&&c==0x2082&&(mask[j]&(1u<<sx)))c=rgb(0x50302c);
  pixel(x+i,y+j,c);
 }}
static void drawplayer(const H *a,int flip,int x,int y){drawskin29(a,flip,x,y,(tile(g.x,g.y)==WATER&&!g.riding)?8:16,rgb(playershirt29()));}
#include "hardrock39art.h"
#include "hole47art.h"
static int holeconnect47(int x,int y){int t=tile(x,y);return in(x,y)&&t==HOLE;}
static void drawhole47(int x,int y,int sx,int sy){sprite(sx,sy,DIRT,0);for(int j=0;j<2;j++)for(int i=0;i<2;i++){int h=holeconnect47(x+(i?1:-1),y),v=holeconnect47(x,y+(j?1:-1));if(h&&v)blitpart(holefull47,16,(1-i)*8,(1-j)*8,sx+i*8,sy+j*8,8,0);else blitpart(holeborder47,24,(h?1:i*2)*8,(v?1:j*2)*8,sx+i*8,sy+j*8,8,0);}}
static int hardrock39(int x,int y){return g.depth==0&&in(x,y)&&tile(x,y)==ROCK&&g.age[y*W+x]==128;}
static void drawhardrock39(int x,int y,int sx,int sy){sprite(sx,sy,DIRT,0);for(int j=0;j<2;j++)for(int i=0;i<2;i++){int a=i?1:-1,b=j?1:-1,h=hardrock39(x+a,y),v=hardrock39(x,y+b),d=hardrock39(x+a,y+b);if(h&&v){if(!d){for(int yy=0;yy<8;yy++)for(int xx=0;xx<8;xx++){H c=hardrockcorner39[(j*8+7-yy)*16+i*8+7-xx];if(c!=0xf81f)pixel(sx+i*8+xx,sy+j*8+yy,c);}}else blitpart(hardrockfull39,16,(1-i)*8,(1-j)*8,sx+i*8,sy+j*8,8,0);}else blitpart(hardrockborder39,24,(h?1:i*2)*8,(v?1:j*2)*8,sx+i*8,sy+j*8,8,0);}}
static void connected(int t,int x,int y,int sx,int sy){int k=t==GRASS?0:t==SAND?1:t==ROCK?2:3;int f=k==3?3+(animtick/10)%8:k; sprite(sx,sy,DIRT,0);for(int j=0;j<2;j++)for(int i=0;i<2;i++){int dx=i?1:-1,dy=j?1:-1,h=connects(t,visualtile(x+dx,y)),v=connects(t,visualtile(x,y+dy)),di=connects(t,visualtile(x+dx,y+dy));if(h&&v){if(!di&&k==2){for(int yy=0;yy<8;yy++)for(int xx=0;xx<8;xx++){H c=rockcorner[0][(j*8+7-yy)*16+i*8+7-xx];if(c!=0xf81f)pixel(sx+i*8+xx,sy+j*8+yy,c);}}else blitpart(terrainfull[f],16,(1-i)*8,(1-j)*8,sx+i*8,sy+j*8,8,0);}else blitpart(borders[k],24,(h?1:i*2)*8,(v?1:j*2)*8,sx+i*8,sy+j*8,8,0);}}
#include "biome19art.h"
static int treespecies19(int x,int y){if(!in(x,y)||tile(x,y)!=TREE)return -1;int k=g.age[y*W+x];return k>=1&&k<=7?k-1:0;}
static void drawtree19(int x,int y,int sx,int sy){int k=treespecies19(x,y);if(k<0)k=0;for(int j=0;j<2;j++)for(int i=0;i<2;i++){int dx=i?1:-1,dy=j?1:-1;int join=treespecies19(x+dx,y)==k&&treespecies19(x,y+dy)==k&&treespecies19(x+dx,y+dy)==k;blitpart(join?treefull19[k]:tree19[k],16,(join?1-i:i)*8,j*8,sx+i*8,sy+j*8,8,0);}}
static int cloudneighbor19(int x,int y){return in(x,y)&&tile(x,y)!=HOLE;}
static void connected19(int t,int x,int y,int sx,int sy){int cloud=t==DIRT&&g.depth==5;const H*full=cloud?cloud19[0]:lava19[0]+((animtick/10)%8)*256;const H*border=cloud?cloudborder19[0]:lavaborder19[0];if(!cloud)sprite(sx,sy,DIRT,0);for(int j=0;j<2;j++)for(int i=0;i<2;i++){int dx=i?1:-1,dy=j?1:-1;int h=cloud?cloudneighbor19(x+dx,y):connects(WATER,visualtile(x+dx,y)),v=cloud?cloudneighbor19(x,y+dy):connects(WATER,visualtile(x,y+dy)),d=cloud?cloudneighbor19(x+dx,y+dy):1;int xx=sx+i*8,yy=sy+j*8;if(h&&v){if(cloud&&!d){for(int b=0;b<8;b++)for(int a=0;a<8;a++){H c=cloud19[1][(j*8+7-b)*16+i*8+7-a];if(c!=0xf81f)pixel(xx+a,yy+b,c);}}else blitpart(full,16,(1-i)*8,(1-j)*8,xx,yy,8,0);}else blitpart(border,24,(h?1:i*2)*8,(v?1:j*2)*8,xx,yy,8,0);}}
static void drawflower19(int x,int y,int sx,int sy){int id=flowerid(x,y);for(int i=0;i<19;i++)if(flowers[i]==id){blitpart(flower19[i],16,0,0,sx,sy,16,0);break;}}

static const char *pausenames[]={"RESUME","SETTINGS","GAME LOG","HELP","SAVE WORLD","EXIT","CHEATS"};
static int playchoice,exitchoice,exitfailed;
static int cheatchoice,telechoice;
static const int telelevels[]={5,0,1,2,3,4};
static const char *const telenames[]={"SKY","SURFACE","IRON CAVE","GOLD CAVE","GEM CAVE","DUNGEON","BACK"};
static void mtext(int x,int y,const char*s,U c){H v=rgb(c);for(;*s;s++,x+=8){int ch=(B)*s;if(ch<32||ch>126)continue;for(int j=0;j<8;j++)for(int i=0;i<8;i++)if(menufont[ch-32][j]&(1<<i))pixel(x+i,y+j,v);}}
static int udigits(char*s,U n){char rev[10];int k=0;do{rev[k++]='0'+n%10;n/=10;}while(n);for(int i=0;i<k;i++)s[i]=rev[k-1-i];s[k]=0;return k;}
static int digits(char*s,int n){char rev[10];int k=0;do{rev[k++]='0'+n%10;n/=10;}while(n&&k<9);for(int i=0;i<k;i++)s[i]=rev[k-1-i];s[k]=0;return k;}
static void mnumber(int x,int y,int n,U c){char b[12];digits(b,n);mtext(x,y,b,c);}
static int ratioformat(char *b,int current,int maximum){int n=digits(b,current);b[n++]='/';return n+digits(b+n,maximum);}
static void ratio_right(int right,int y,int current,int maximum,U color){char b[24];int n=ratioformat(b,current,maximum);mtext(right-n*8,y,b,color);}
static void drawtool(int x,int y,int e,int flip){int i=toolidx(e);if(i>=0)blitpart(toolart[i],8,0,0,x,y,8,flip);}

static const char*equipname(int e){int i=toolidx(e);return i<0?"EMPTY HAND":toolnames[i];}
static void panel(int x,int y,int w,int h,const char*title){if(mode==6){box(x,y,w,h,0x555555);box(x+2,y+2,w-4,h-4,0xf0f0f0);box(x+4,y+4,w-8,h-8,0xc6c6c6);int len=0;while(title[len])len++;box(x+8,y,len*8,8,0xc6c6c6);mtext(x+8,y,title,0x252525);return;}for(int j=0;j<h;j+=8)for(int i=0;i<w;i+=8){int xe=i==0||i==w-8,ye=j==0||j==h-8;const H*a=menuframe[xe&&ye?0:ye?1:xe?2:3];for(int yy=0;yy<8;yy++)for(int xx=0;xx<8;xx++){H c=a[(j==h-8?7-yy:yy)*8+(i==w-8?7-xx:xx)];if(c!=0xf81f)pixel(x+i+xx,y+j+yy,c);}}int len=0;while(title[len])len++;box(x+8,y,len*8,8,0x181878);mtext(x+8,y,title,0xffff80);}
static void pquantity(int x,int y,int have,int need){char b[20];int k=digits(b,have);b[k++]='/';digits(b+k,need);mtext(x,y,b,mode==6?(have>=need?0x202020:0x982020):(have>=need?0xffffff:0xe08080));}
#include "catalogmenu.h"
#include "furnituremenu.h"
/* Switch to the start of the normal dawn/dusk transition, or reverse a
   transition at matching brightness. Time continues at its normal rate. */
static int time_target_night24(void){int phase=g.day%4320;return !(g.day>=2700&&(phase>=2700||phase<180));}
static void timecheat24(void){int phase=g.day%4320,target;if(time_target_night24())target=phase>=180&&phase<540&&g.day>=4320?3060-(phase-180):2700;else target=phase>=2700&&phase<3060?540-(phase-2700):180;int delta=(target-phase+4320)%4320;if(!delta)delta=4320;if(g.day>1000000000-delta)g.day-=4320;g.day+=delta;mode=0;notice(time_target_night24()?"DAWN STARTED":"DUSK STARTED");}
static void drawmenu(void){const U white=0xffffff,yellow=0xffff80;
 if(mode==28){panel(8,8,304,216,"GAME LOG");box(120,8,128,8,0x181878);mtext(120,8,"SEED:",yellow);if(worldseed){char sb[11];udigits(sb,worldseed);mtext(168,8,sb,yellow);}else mtext(168,8,"UNKNOWN",yellow);int y=204;for(int i=logscroll;i<logcount&&y>=24;i++){int pos=(loghead+LOG_CAP-1-i)%LOG_CAP;char t[LOG_TEXT+16];copy_notice(t,loglines[pos]);int len=0;while(t[len])len++;if(logrepeat[pos]>1){t[len++]=' ';t[len++]='(';len+=udigits(t+len,logrepeat[pos]);t[len++]=')';t[len]=0;}int lines=(len+35)/36;if(y-(lines-1)*10<24)break;for(int l=lines-1;l>=0;l--){char row[37];int k=0;for(;k<36&&t[l*36+k];k++)row[k]=t[l*36+k];row[k]=0;mtext(16,y,row,i==logscroll?yellow:white);y-=10;}y-=3;}if(!logcount)mtext(16,32,"NO MESSAGES YET",white);return;}

 if(mode==26){panel(16,32,288,136,"EXIT WORLD?");mtext(32,48,"SAVE BEFORE EXITING?",yellow);static const char *opts[]={"SAVE AND EXIT","EXIT WITHOUT SAVING","CANCEL"};for(int i=0;i<3;i++){mtext(40,72+i*20,opts[i],i==exitchoice?yellow:white);if(i==exitchoice)mtext(24,72+i*20,">",yellow);}if(exitfailed)mtext(32,132,"SAVE FAILED - TRY AGAIN",0xffaaaa);return;}
 if(mode==20){panel(24,16,272,168,"CHEATS");const char*opts[]={cheats?"ITEM CHEATS ON":"ITEM CHEATS OFF","TELEPORT TO LEVEL",time_target_night24()?"CHANGE TO NIGHT":"CHANGE TO DAY","TELEPORT TO AIR WIZARD","TELEPORT TO OBSIDIAN KNIGHT","BACK"};for(int i=0;i<6;i++){mtext(48,32+i*20,opts[i],i==cheatchoice?yellow:white);if(i==cheatchoice)mtext(32,32+i*20,">",yellow);}return;}
 if(mode==21){panel(40,8,240,168,"TELEPORT");for(int i=0;i<7;i++){int yy=24+i*20;mtext(64,yy,telenames[i],i<6&&telelevels[i]==g.depth?yellow:white);if(i==telechoice)mtext(48,yy,">",yellow);}return;}
 if(mode==29){drawrepair();return;}if(mode==10){drawchest();return;}if(mode==6||mode==9){drawcatalog();return;}
 {panel(48,16,224,cheatvisible?136:120,"PAUSED");for(int i=0;i<6+cheatvisible;i++){int yy=28+i*18;mtext(64,yy,pausenames[i],i==6&&cheats?yellow:white);if(i==choice){mtext(52,yy,">",white);mtext(260,yy,"<",white);}}}}
#include "mobdraw.h"
#include "effects18art.h"
static void draweffects18(int ox,int oy){for(int i=0;i<96;i++){VisualParticle*p=&effects18[i];if(!p->life||p->depth!=g.depth)continue;int x=p->x/256-ox,y=p->y/256-oy;if(x<=-8||y<=-8||x>=328||y>=VIEW_H+8)continue;if(p->kind==0)blitpart(smash18,16,0,0,x-8,y-8,16,0);else if(p->kind==1)blitpart(splash18[(p->life/6)%4],8,0,0,x-4,y-4,8,0);else if(p->kind==3)blitpart(glint18,8,0,0,x-4,y-4,8,0);else if(p->kind==4)blitpart(fire18,8,0,0,x-4,y-4,8,0);else box(x,y,2,2,0xc6b39a);}}
#include "dropdraw15.h"
#include "bookmenu.h"
#include "title16.h"
static const char*skinnames18[]={"PAUL","PAUL CAPE"};
static void drawsettings18(void){box(0,0,320,240,0x101010);panel(8,8,304,208,"SETTINGS");mtext(24,28,sfx_enabled?"SOUND EFFECTS ON":"SOUND EFFECTS OFF",settingschoice==0?0xffff80:0xffffff);mtext(24,52,music_enabled?"MUSIC ON":"MUSIC OFF",settingschoice==1?0xffff80:0xffffff);mtext(24,76,"SKIN <",settingschoice==2?0xffff80:0xffffff);mtext(88,76,skinnames18[skin18],0xffffff);mtext(280,76,">",0xffffff);for(int d=0;d<4;d++)drawskin29(skinframe(0,d<2?d:2),d==2,92+d*32,92,16,rgb(playershirt29()));mtext(24,122,"SFX VOLUME <",settingschoice==3?0xffff80:0xffffff);ratio_right(280,122,sfx_volume,100,0xffffff);mtext(24,146,"MUSIC VOL <",settingschoice==4?0xffff80:0xffffff);ratio_right(280,146,music_volume,100,0xffffff);mtext(24,178,"BACK",settingschoice==5?0xffff80:0xffffff);mtext(16,224,"LEFT/RIGHT ADJUST  B BACK",0xffffff);}
#include "help21.h"
static int facingtile(void){int x,y;targettile44(&x,&y);return tile(x,y);}
/* Shared context for both the HUD and the original MENU/CRAFT actions. */
static int facingaction(void){int t=facingtile(),id=placeditem(t),st=stationtype(t);if(st)return st;if(id==I_CHEST||t==110||t==112)return 8;if(id==I_SIGN)return 10;if(id==I_BOAT)return 11;if(beditem(id))return 9;return 0;}
static const char *actionlabel(int action){return action>=1&&action<=7?stationnames[action]:action==8?"CHEST":action==9?"SLEEP":action==10?"SIGN":action==11?"BOAT":"HAND CRAFT";}
/* Physical X/Y are opposite the prior assumed SDL labels on the tested device. Keep working key actions. */
static const char *xhud(void){return "INVENTORY";}
static const char *yhud(void){return actionlabel(facingaction());}
#include "worldslots32.h"
#include "questmenu39.h"
static void drawplacement44(int ox,int oy){if(mode||!g.active||!itemcount(g.active-1)||!placementpreview44(g.active-1))return;int x,y;targettile44(&x,&y);if(!in(x,y))return;int sx=x*16-ox,sy=y*16-oy;/* White tile outline, after lighting so it remains visible in darkness. */for(int i=0;i<16;i++){pixel(sx+i,sy,0xffff);pixel(sx+i,sy+15,0xffff);pixel(sx,sy+i,0xffff);pixel(sx+15,sy+i,0xffff);}}
/* Direction-specific sprite offsets, in logical game pixels. */
static void weaponoffset51(int dir,int attacking,int *x,int *y){
 if(dir==0){*x+=attacking?8:4;*y-=attacking?8:3;}else if(dir==1){*x+=4;*y+=4;}else *y-=2;
}
static void drawweapon51(int dir,int player_y,int fishing){
 if(!attacktime||!attackitem){int hand=heldid();if(handheld50(hand)&&itemcount(hand)){
 int xx=dir==2?159:dir==3?169:168,yy=player_y+(dir==1?-1:6);
 if(fishing){xx=164+dx[dir]*8;yy=player_y+4+dy[dir]*8;}
 weaponoffset51(dir,0,&xx,&yy);int ti=itemtool(hand);const H* sprite=ti>=0?toolart[ti]:itemart[hand];blitpart(sprite,8,0,0,xx,yy,8,(dir==2)^(bowtier(hand)>=0));
 }}
 if(attacktime){int x=160,y=96+PLAYER_SHIFT_Y;weaponoffset51(dir,1,&x,&y);int vertical=dir<2;for(int j=0;j<2;j++)for(int a=0;a<2;a++){if((vertical&&j)||( !vertical&&a))continue;int sx=x+(vertical?a*8:dir==2?-4:12),sy=y+(vertical?(dir==1?-4:12):j*8);int flip=vertical?a:dir==2;int vf=vertical?dir==0:j;const H*art=combatart[vertical?4:5];for(int yy=0;yy<8;yy++)for(int xx=0;xx<8;xx++){H c=art[(vf?7-yy:yy)*8+(flip?7-xx:xx)];if(c!=0xf81f)pixel(sx+xx,sy+yy,c);}}if(attackitem){drawtool(x+(dir==2?-4:dir==3?12:4),y+(dir==1?-4:dir==0?12:4),attackitem,dir==1||dir==2);}}
}
/* Menu prompts are rendered after the panel so
   the selected row and any clamped cursor determine the visible actions. */
static const char *menucontrols54(void){
 switch(mode){
 case 6: return catalogstation==0&&!cheats?"A CRAFT X INV B BACK":repairstation()?(catalogstation==1?"A CRAFT Y REPAIR X INV B BACK </>":"A CRAFT Y FIX GEAR X INV B BACK </>"):"A CRAFT X INV B BACK </> CATEGORY";
 case 9: {int slot=0,id=catalogrow(catselection,&slot);if(id==-2)return "X/B BACK </> CATEGORY";if(id==-1)return "A EQUIP X/B BACK </> CATEGORY";if(id==I_AWKWARD_POTION)return "A INFO R2 DROP X/B BACK </>";if(consumable50(id))return "A CONSUME R2 DROP X/B BACK </>";return "A EQUIP R2 DROP X/B BACK </>";}
 case 10: return "Y SIDE A ONE R2 STACK X INV B BACK </>";
 case 12: return "D-PAD READ X INV B CLOSE";
 case 13: return "D-PAD EDIT A NEXT X INV B DONE";
 case 14: return "A RESPAWN";
 case 29: return "UP/DOWN SELECT A REPAIR B BACK";
 case 28: return "UP/DOWN SCROLL </> PAGE B BACK";
 default: return "UP/DOWN SELECT A CONFIRM B BACK";
 }
}
/* Outline glyphs, rather than obscuring the world with a solid footer. */
static void hudtext(int x,int y,const char*s,U c){
 for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)if(dx||dy)mtext(x+dx,y+dy,s,0);
 mtext(x,y,s,c);
}
/* Round up so an active potion never displays 0:00. */
static void potion_time(char b[5],int ticks){int sec=(ticks+59)/60;if(sec>599)sec=599;b[0]='0'+sec/60;b[1]=':';b[2]='0'+sec%60/10;b[3]='0'+sec%10;b[4]=0;}
static void drawpotions(int bottom){int ids[9],n=0;for(int i=0;i<9;i++)if(g.effects[i]>0)ids[n++]=i;
 for(int j=0;j<n;j++){int row=j/5,count=n-row*5;if(count>5)count=5;int x=318-count*44+(j%5)*44,y=bottom-row*10,i=ids[j];char b[5];potion_time(b,g.effects[i]);blitpart(itemart[effectids[i]],8,0,0,x,y,8,0);hudtext(x+10,y,b,0xffffff);}}
static void hudratio(int right,int y,int current,int maximum,U c){char b[24];int n=ratioformat(b,current,maximum);hudtext(right-n*8,y,b,c);}
static int wearvisible(int current,int maximum){return maximum>0&&(current*5>maximum*2||animtick%30<15);}
static void drawcontrols54(void){if(mode)hudtext(4,230,menucontrols54(),0xffffff);else{hudtext(4,230,"A USE X INV Y",0xaab8a8);hudtext(116,230,yhud(),0xaab8a8);if(worlddropallowed())hudtext(264,230,"R2 DROP",0xaab8a8);}}
static void draw(void){notice_expire();if(mode==27){drawquests();return;}if(mode==18||mode==19){drawhelp21();return;}if(mode==15){drawtitle();return;}if(mode>=22&&mode<=25){drawslots32();return;}if(mode==17){drawsettings18();return;}box(0,0,320,240,0x18221c);int ox=px-168,oy=py-104-PLAYER_SHIFT_Y,cx=ox/16-1,cy=oy/16-1;if(g.depth==5)for(int yy=-(oy/4&7);yy<VIEW_H;yy+=8)for(int xx=-(ox/4&7);xx<320;xx+=8)blitpart(cloud19[2],16,0,0,xx,yy,8,0);for(int y=cy;y<cy+18;y++)for(int x=cx;x<cx+23;x++){int t=tile(x,y),sx=x*16-ox,sy=y*16-oy;if(sx<=-20||sy<=-20||sx>=324||sy>=VIEW_H+4)continue;if(g.depth==5&&(!in(x,y)||t==HOLE)){}else if(t==111){blitpart(placedart[placedartindex(I_OBSIDIAN_BRICK)],16,0,0,sx,sy,16,0);blitpart(statueart,16,0,0,sx,sy,16,0);}else if(g.depth==5&&t==DIRT)connected19(DIRT,x,y,sx,sy);else if(t==HOLE)drawhole47(x,y,sx,sy);else if(t==LAVA)connected19(LAVA,x,y,sx,sy);else if(g.depth==5&&t==GEMORE){connected19(DIRT,x,y,sx,sy);blitpart(cloudoreart,16,0,0,sx,sy,16,0);}else if(g.depth==5&&(t==UP||t==DOWN)){connected19(DIRT,x,y,sx,sy);blitpart(extra[t==DOWN?0:1],16,0,0,sx,sy,16,0);}else if(t==TORCH){int base=baseat(y*W+x);if(base==GRASS||base==SAND)connected(base,x,y,sx,sy);else if(constructionfloor(base)){sprite(sx,sy,DIRT,0);int b=placedartindex(placeditem(base));if(b>=0)blitpart(placedart[b],16,0,0,sx,sy,16,0);}else if(base==DIRT&&g.depth==5)connected19(DIRT,x,y,sx,sy);else sprite(sx,sy,base,0);blitpart(extra[3],16,0,0,sx,sy,16,0);}else if(t==112){int base=baseat(y*W+x);if(base==GRASS||base==SAND)connected(base,x,y,sx,sy);else if(constructionfloor(base)){sprite(sx,sy,DIRT,0);int b=placedartindex(placeditem(base));if(b>=0)blitpart(placedart[b],16,0,0,sx,sy,16,0);}else sprite(sx,sy,DIRT,0);blitpart(dungeonchestart,16,0,0,sx,sy,16,0);}else if(t==110){int base=baseat(y*W+x);if(base==GRASS||base==SAND)connected(base,x,y,sx,sy);else if(constructionfloor(base)){sprite(sx,sy,DIRT,0);int b=placedartindex(placeditem(base));if(b>=0)blitpart(placedart[b],16,0,0,sx,sy,16,0);}else sprite(sx,sy,DIRT,0);blitpart(lockedchestart,16,0,0,sx,sy,16,0);}else if(hardrock39(x,y))drawhardrock39(x,y,sx,sy);else if(t==GRASS||t==SAND||t==ROCK||t==WATER)connected(t,x,y,sx,sy);else if(t==TREE||t==SAPLING||t==FLOWER||t==CACTUS){connected(t==CACTUS?SAND:GRASS,x,y,sx,sy);if(t==FLOWER)drawflower19(x,y,sx,sy);else if(t==TREE)drawtree19(x,y,sx,sy);else if(t==CACTUS)blitpart(newtiles[1],16,0,0,sx,sy,16,0);else sprite(sx,sy,t,0);}else if(t==CROP||t==WHEAT){int j=y*W+x,stage=cropstage37(j)*5/7;blitpart(farmart[(g.damage[j]&7)?1:0],16,0,0,sx,sy,16,0);blitpart(wheatart[stage],16,0,0,sx,sy,16,0);}else if(t==FARM||t==HOLE||t==PATH||t==LAVA||(t>=POTATOCROP&&t<=HELLCROP)){int j=y*W+x,age=in(x,y)?g.age[j]:0,stage=cropkind(t)?cropstage37(j):0;int art=t==FARM?(age?1:0):t==HOLE?2:t==PATH?3:t==LAVA?4:t==POTATOCROP?5+stage*5/7:11+(t-CARROTCROP)*4+stage*3/7;if(art>26)art=26;if(cropkind(t))blitpart(farmart[(g.damage[j]&7)?1:0],16,0,0,sx,sy,16,0);else sprite(sx,sy,DIRT,0);blitpart(farmart[art],16,0,0,sx,sy,16,0);}else if(t==IRON||t==GOLDORE||t==GEMORE||t==LAPIS||t==COAL){sprite(sx,sy,DIRT,0);int ore=t==IRON?0:t==GOLDORE?1:t==GEMORE?2:t==LAPIS?3:4;blitpart(oreart[ore],16,0,0,sx,sy,16,0);}else if(placeditem(t)>=0){int id=placeditem(t),art=placedartindex(id),base=DIRT;if(in(x,y)){base=baseat(y*W+x);}if(id==I_BOAT){connected(WATER,x,y,sx,sy);}else if(furnitureitem(id)||id==I_SIGN||fenceindex(t)>=0){if(base==GRASS||base==SAND)connected(base,x,y,sx,sy);else if(constructionfloor(base)){int b=placedartindex(placeditem(base));sprite(sx,sy,DIRT,0);if(b>=0)blitpart(placedart[b],16,0,0,sx,sy,16,0);}else if(base==DIRT&&g.depth==5)connected19(DIRT,x,y,sx,sy);else sprite(sx,sy,base,0);}else sprite(sx,sy,DIRT,0);if(spawnertype(id)>=0)blitpart(spawnerart,16,0,0,sx,sy,16,0);else if(id==I_BOAT)blitpart(boatframes[0][0],24,0,0,sx-4,sy-4,24,0);else if(!drawconstruction(t,x,y,sx,sy)&&art>=0)blitpart(placedart[art],16,0,0,sx,sy,16,0);}else if(t<WHEAT){sprite(sx,sy,DIRT,0);sprite(sx,sy,t,0);}else{sprite(sx,sy,DIRT,0);int e=t==DOWN?0:t==UP?1:t==IRON?2:t==TORCH?3:t==CROP?4:t==WHEAT?5:-1;if(e>=0)blitpart(extra[e],16,0,0,sx,sy,16,0);else{box(sx+2,sy+2,12,12,t==COAL?0x383838:t==BENCH?0x996333:t==OVEN?0x9a5a38:0x777777);box(sx+5,sy+5,6,6,0x242424);}}}drawmobs(ox,oy);drawdrops(ox,oy);draweffects18(ox,oy);for(int i=0;i<16;i++){Hit*h=&hits[i];if(!h->life||h->depth!=g.depth)continue;int x=h->x/16,y=h->y/16;if(!in(x,y))continue;int hp=hardrock39(x,y)?200:blockhp(tile(x,y)),d=g.damage[y*W+x];if(hp&&d>0&&d<hp){int sx=x*16-ox,sy=y*16-oy;box(sx,sy-3,16,2,0x382121);box(sx,sy-3,(hp-d)*16/hp,2,0xd94b43);}}int frame=(walkdist>>3)&1;int dir=attacktime?attackdir:g.dir;int f=dir<2?dir:2+frame;int held=g.active-1;int fishing=g.fishwait&&fishlevel(held)>=0;int carrying=(U)held<ITEM_COUNT&&itemcount(held)>0&&!handheld50(held)&&!consumable50(held);int art=carrying?placedartindex(held):-1;if(g.riding){int row=dir>=2,bi=(dir==1||dir==3?2:0)+frame;blitpart(boatframes[row][bi],24,0,0,156,92+PLAYER_SHIFT_Y,24,0);}int large=carrying&&(furnitureitem(held)||held==I_SIGN)&&art>=0;int swimming=tile(g.x,g.y)==WATER&&!g.riding;int player_y=96+PLAYER_SHIFT_Y+(swimming?4:0);if(swimming){int f=(animtick/8)&1;blitpart(swim18[f],8,0,0,160,player_y+3,8,0);blitpart(swim18[f],8,0,0,168,player_y+3,8,1);}if(dir==1)drawweapon51(dir,player_y,fishing);drawplayer(skinframe(carrying,f),dir<2?frame:dir==2,160,player_y);if(dir!=1)drawweapon51(dir,player_y,fishing);if(carrying){if(held==I_BOAT)blitpart(boatframes[0][0],24,0,0,156,76+PLAYER_SHIFT_Y,24,0);else if(spawnertype(held)>=0)blitpart(spawnerart,16,0,0,160,84+PLAYER_SHIFT_Y,16,0);else if(held==I_DUNGEON_CHEST)blitpart(lockedchestart,16,0,0,160,84+PLAYER_SHIFT_Y,16,0);else if(large)blitpart(placedart[art],16,0,0,160,84+PLAYER_SHIFT_Y,16,0);else blitpart(itemart[held],8,0,0,164,90+PLAYER_SHIFT_Y,8,0);}

for(int i=0;i<16;i++){Hit*h=&hits[i];if(h->life&&h->depth==g.depth){int x=h->x-ox-4,y=h->y-oy-8-(36-h->life)/3;mnumber(x+1,y+1,h->amount,0x101010);mnumber(x,y,h->amount,h->armor?0xb0b0b0:0xff5050);}}
worldlight(ox,oy);drawplacement44(ox,oy);const char*heldname=g.active?itemnames[g.active-1]:equipname(g.equip);int heldlen=0;while(heldname[heldlen])heldlen++;int wearid=heldid(),heldcap=wearid>=0&&(maxdur(wearid)>0||fishlevel(wearid)>=0)?displaycap(wearid):0,heldwear=heldcap?displaycond(g.invwear,wearid,g.heldslot):0;char weartext[24];int wearwidth=heldcap?8*ratioformat(weartext,heldwear,heldcap)+8:0;int heldx=94+g.extrahealth*8,heldy=210;if(heldx+12+heldlen*8+wearwidth>319){heldx=4;heldy=188;}for(int i=0;i<maxhp();i++)blitpart(combatart[i<g.hp?0:1],8,0,0,4+i*8,210,8,0);for(int i=0;i<10;i++){blitpart(combatart[i<g.stamina?2:3],8,0,0,4+i*8,220,8,0);}for(int i=0;i<10;i++){blitpart(hungerart[i<g.hunger?0:1],8,0,0,94+i*8,220,8,0);}if(g.armor){int filled=g.armorhp*10/100;for(int i=0;i<10&&i<=filled;i++)blitpart(itemart[g.armor-1],8,0,0,180+i*8,220,8,0);if(wearvisible(g.armorhp,armorcap(g.armor-1)))hudratio(319,220,g.armorhp,armorcap(g.armor-1),0xffffff);}if(g.active){blitpart(itemart[g.active-1],8,0,0,heldx,heldy,8,0);hudtext(heldx+12,heldy,heldname,0xffffff);}else{if(g.equip)drawtool(heldx,heldy,g.equip,0);hudtext(heldx+12,heldy,heldname,0xffffff);}if(heldcap&&wearvisible(heldwear,heldcap))hudratio(319,heldy,heldwear,heldcap,0xffffff);hudtext(4,198,msg,0xffdf8c);drawpotions(heldy==188?178:188);if(!mode&&qlife>0&&qnotice>=0){box(0,0,320,22,0x101010);mtext(4,2,qnotice>=Q_COUNT?"QUEST COMPLETE":"QUEST TASK COMPLETE",0xffff80);mtext(4,12,qnotice>=Q_COUNT?qgroups[qnotice-Q_COUNT]:qnames[qnotice],0xffffff);}if(mode==14){panel(48,54,224,88,"YOU DIED");mtext(64,76,"RECOVER YOUR ITEMS",0xffffff);}else if(mode==30){panel(72,88,176,48," ");mtext(128,108,"ZZzzz...",0xffffff);}else if(mode==13)drawsign();else if(mode==12)drawbook();else if(mode)drawmenu();if(mode!=30)drawcontrols54();}
static void returnheld(void){int id=heldid();g.active=0;g.equip=HAND;g.heldslot=0;g.fishwait=0;if(id>=0)syncmirror(id);}
static void return_to_title(void){active_slot=-1;cheats=cheatvisible=cheatseq=0;mode=15;titlechoice=0;choice=0;notice("");}
/* Cheat teleport uses the normal layer swap, never edits terrain or boss flags. */
static int teleport22(int target){
 if(target<0||target>5)return 0;
 if(target==g.depth){notice("ALREADY ON THIS LEVEL");mode=0;return 1;}
 if(g.riding&&itemcount(I_BOAT)>=itemlimit(I_BOAT)){notice("MAKE ROOM FOR BOAT");return 0;}
 int bx=-1,by=-1,best=2*W*W;const B *map=layerdata(target,0),*age=layerdata(target,1);
 /* Inspect the destination first; a failed teleport must not move anything. */
 for(int y=0;y<W;y++)for(int x=0;x<W;x++){int i=y*W+x,t=map[i];if(t==LAVA||t==HOLE||t==UP||t==DOWN||!walk_tile(t,age[i],target))continue;
  int danger=0;for(int b=0;b<2;b++)if(g.bosshealth[b]>0&&g.bossdepth[b]==target&&absint(g.bossx[b]-x*16-8)<32&&absint(g.bossy[b]-y*16-8)<32)danger=1;if(danger)continue;
  int dx=x-g.x,dy=y-g.y,d=dx*dx+dy*dy;if(d<best){best=d;bx=x;by=y;}}
 if(bx<0){notice("NO SAFE LANDING");return 0;}
 int c=cheats,oldx=g.x,oldy=g.y;g.x=bx;g.y=by;syncpos();cheats=1;changelevel(target);cheats=c;
 if(g.depth!=target){g.x=oldx;g.y=oldy;syncpos();notice("TELEPORT FAILED");return 0;}
 g.fishwait=0;notice(telenames[target==5?0:target+1]);mode=0;return 1;
}
/* Find a safe nearby tile without altering terrain or resurrecting bosses. */
static int teleportboss38(int b){
 if(b<0||b>1)return 0;
 int target=b?4:5,tx=-1,ty=-1;
 if(g.bosshealth[b]>0&&g.bossdepth[b]==target){tx=g.bossx[b]/16;ty=g.bossy[b]/16;if(g.depth==target&&mobs[NORMALMOBS+b].hp>0&&mobs[NORMALMOBS+b].type==AIRWIZARD+b){tx=mobs[NORMALMOBS+b].x/16;ty=mobs[NORMALMOBS+b].y/16;}}
 else if(b){const B*m=layerdata(target,0);for(int i=0;i<N;i++)if(m[i]==111){tx=i%W;ty=i/W;break;}}
 if(tx<0||ty<0){mode=0;notice("BOSS NOT ACTIVE");return 0;}
 if(g.riding&&itemcount(I_BOAT)>=itemlimit(I_BOAT)){mode=0;notice("MAKE ROOM FOR BOAT");return 0;}
 const B*m=layerdata(target,0),*age=layerdata(target,1);int best=-1,score=2*W*W;
 for(int y=0;y<W;y++)for(int x=0;x<W;x++){int i=y*W+x,t=m[i],dx=x-tx,dy=y-ty,d=dx*dx+dy*dy;if(d<4||d>64||t==UP||t==DOWN||!stairground27(m,age,target,x,y)||!stairexit27(m,age,target,x,y))continue;int occupied=0;if(target==g.depth)for(int j=0;j<MOBMAX;j++)if(mobs[j].hp>0&&absint(mobs[j].x-x*16-8)<12&&absint(mobs[j].y-y*16-8)<12)occupied=1;if(!occupied&&d<score){best=i;score=d;}}
 if(best<0){mode=0;notice("NO SAFE BOSS LANDING");return 0;}
 int c=cheats,oldx=g.x,oldy=g.y;g.x=best%W;g.y=best/W;syncpos();cheats=1;changelevel(target);cheats=c;
 if(g.depth!=target){g.x=oldx;g.y=oldy;syncpos();mode=0;notice("TELEPORT FAILED");return 0;}
 g.fishwait=0;mode=0;notice(b?(g.bosshealth[1]>0?"OBSIDIAN KNIGHT":"KNIGHT STATUE - ATTACK TO SUMMON"):"AIR WIZARD");return 1;
}
static void cyclegear(int dir){int ids[BAGCAP],slots[BAGCAP],n=0,current=-1;for(int j=ITEM_COUNT-1;j>=0;j--){int id=invorder[j]-1;if(id<0||!handheld50(id))continue;for(int s=0;s<slotcount(itemcount(id),id)&&n<BAGCAP;s++){ids[n]=id;slots[n]=slotindex(id,s);if(heldid()==id&&g.heldslot==slots[n])current=n;n++;}}if(n){int next=current<0?(dir>0?0:n-1):(current+n+dir)%n;equipinstance(ids[next],slots[next]);}}
/* One-shot resume record for a cooperative return through the standalone launcher. */
typedef struct {int slot;char name[SLOT_NAME+1];} HandoffResume;
static int handoffwrite(void){HandoffResume r={0};r.slot=active_slot;namecopy(r.name,slot_names[active_slot]);int f=open("handoff-resume.tmp",577,0644);if(f<0)return 0;int n=write(f,&r,sizeof r),c=close(f);if(n==sizeof r&&c==0&&rename("handoff-resume.tmp","handoff-resume.dat")==0)return 1;unlink("handoff-resume.tmp");return 0;}
static int handoffresume(void){HandoffResume r={0};int f=open("handoff-resume.dat",0);if(f<0)return 0;int n=read(f,&r,sizeof r);B extra;int trailing=read(f,&extra,1);close(f);if(unlink("handoff-resume.dat")!=0){notice("RESUME RECORD ERROR");return 0;}if(n!=sizeof r||trailing!=0||r.slot<0||r.slot>=SLOT_COUNT||!slot_valid[r.slot]||!validname(r.name)||!same_name(r.name,slot_names[r.slot])){notice("RESUME WORLD UNAVAILABLE");return 0;}return openworld(r.slot,15);}
static int switcher_requested;
static int menuactions[3]={1,2,3};
static void handoffrequest(int gesture){if(gesture<1||gesture>3)return;int action=menuactions[gesture-1];if(action<1||action>3)return;if(active_slot>=0){if(!save())return;if(!handoffwrite()){notice("RESUME RECORD ERROR");return;}}trace("MENU: configured Onion handoff after cleanup");switcher_requested=action;quit=1;}
static void key(int k){if(k==27)return;if(mode==30)return;if(!mode&&(k==116||k==101)){cyclegear(k==116?1:-1);return;}if(mode==6&&remembercraft49(catalogstation)){g.craftsel[catalogstation]=choice;g.craftcat[catalogstation]=category;}if(mode==9){g.invsel=catselection;g.invcat=category;}int a=k==32||k=='a',b=k==306||k=='b',/* Legacy menu flags: x=interact (physical Y), y=inventory (physical X). */x=k==308||k=='y',y=k==304||k=='x';
 if(mode==29){repairkey(k,a,b||k==13);return;}
 if(mode==28){if(b||x||y||k==13||k==27){mode=3;choice=2;}else if(k==273&&logscroll+1<logcount)logscroll++;else if(k==274&&logscroll>0)logscroll--;else if(k==276){logscroll+=10;if(logscroll>=logcount)logscroll=logcount?logcount-1:0;}else if(k==275){logscroll-=10;if(logscroll<0)logscroll=0;}return;}if(mode==27){questkey(k,a,b,x,y);return;}if(!mode&&k==305){mode=27;return;}
 if(mode==15){if(k==273){titlechoice=(titlechoice+4)%5;soundplay(S_SELECT);}else if(k==274){titlechoice=(titlechoice+1)%5;soundplay(S_SELECT);}else if(b)quit=1;else if(a){soundplay(S_CONFIRM);if(titlechoice==0){mode=22;playchoice=0;notice("");scanslots();}else if(titlechoice==1){continueworld();}else if(titlechoice==2){settingsreturn=15;settingschoice=0;mode=17;}else if(titlechoice==3){help_line=0;helpreturn=15;mode=18;}else quit=1;}return;}
 if(mode>=22&&mode<=25){slotkey32(k,a,b,x,y);return;}

 if(mode==18||mode==19){helpkey21(k,b||x||y||k==27||k==13);return;}
 if(mode==17){if(b||k==27||k==13){mode=settingsreturn;return;}if(k==273){settingschoice=(settingschoice+5)%6;soundplay(S_SELECT);}else if(k==274){settingschoice=(settingschoice+1)%6;soundplay(S_SELECT);}else if(settingschoice==2&&(a||k==275||k==276)){skin18=1-skin18;settingssave18();}else if((settingschoice==3||settingschoice==4)&&(a||k==275||k==276)){volume21(settingschoice==4,k==276?-10:10);settingssave18();soundplay(S_SELECT);}else if(a){if(settingschoice==0){sfx_toggle18();settingssave18();}else if(settingschoice==1){music_toggle();settingssave18();}else if(settingschoice==5)mode=settingsreturn;}return;}
 if(mode==20||mode==21){if(b||x||y||k==13){if(mode==21)mode=20;else{mode=3;choice=6;}return;}if(k==273||k==274){int *v=mode==20?&cheatchoice:&telechoice,n=mode==20?6:7;*v=(*v+n+(k==273?-1:1))%n;soundplay(S_SELECT);}else if(a){soundplay(S_CONFIRM);if(mode==20){if(!cheatchoice)cheats=!cheats;else if(cheatchoice==1){telechoice=0;mode=21;}else if(cheatchoice==2){timecheat24();}else if(cheatchoice==3||cheatchoice==4){teleportboss38(cheatchoice-3);}else{mode=3;choice=6;}}else if(telechoice==6)mode=20;else if(!teleport22(telelevels[telechoice])){mode=20;}}return;}
 if(mode==26){if(b||x||y||k==13||k==27){mode=3;choice=5;return;}if(k==273||k==274){exitchoice=(exitchoice+(k==273?2:1))%3;soundplay(S_SELECT);}else if(a){soundplay(S_CONFIRM);if(exitchoice==0){if(save())return_to_title();else exitfailed=1;}else if(exitchoice==1)return_to_title();else{mode=3;choice=5;}}return;}
 if(mode==14){if(a){respawn15();}return;}
 if(mode&&(k>=273&&k<=276))soundplay(S_SELECT);else if(mode&&a)soundplay(S_CONFIRM);
 if(k==13){mode=mode?0:3;choice=0;cheatseq=0;return;}if(k==8&&mode==9){catalogkey(k,a,b,x,y);return;}if(k==305)return;
 if(y&&(mode==6||mode==10||mode==12||mode==13)){catinventory();return;}
 if(mode==13){signkey(k,a,b,x,y);return;}if(mode==12){bookkey(k,a,b,x,y);return;}if(mode==10){chestkey(k,a,b,x,y);return;}if(mode==6||mode==9){catalogkey(k,a,b,x,y);return;}

 if(mode){if(b||x||y){mode=0;cheatseq=0;return;}int n=6+cheatvisible;if(k==273)choice=(choice+n-1)%n;else if(k==274)choice=(choice+1)%n;else if(a){cheatseq=0;if(choice==0)mode=0;else if(choice==1){settingschoice=0;settingsreturn=3;mode=17;}else if(choice==2){logscroll=0;mode=28;}else if(choice==3){help_line=0;helpreturn=3;mode=18;}else if(choice==4){if(save())notice("WORLD SAVED");}else if(choice==5){exitchoice=0;exitfailed=0;mode=26;}else if(choice==6&&cheatvisible){cheatchoice=0;mode=20;}}return;}
 if(k==8&&worlddropallowed()){int id=heldid(),index=g.heldslot,n=k==8?slotqty(itemcount(id),id,index/stackcap(id)):1;if(dropitem(id,n,px+dx[g.dir]*10,py+dy[g.dir]*10,getcond(g.invwear,id,index)))invremove(id,index,n);return;}if(k>=273&&k<=276){move(k==273?1:k==274?0:k==275?3:2);}else if(a)gather();else if(x||y){if(y){catinventory();return;}int action=facingaction();if(action>=8){openfurniture();return;}catalogopen(action);}else if(b){if(g.riding){if(tile(g.x,g.y)==WATER){notice("REACH LAND FIRST");}else if(itemcount(I_BOAT)<itemlimit(I_BOAT)){itemgain(I_BOAT,1);g.riding=0;g.boatsteps=0;notice("BOAT RECOVERED");}}else if(!pickupfacing()&&g.active&&!handheld50(g.active-1)&&!g.fishwait)returnheld();}}

/* Keep all pressed directions, newest first. Releasing the latest key restores
   the previous still-held direction rather than stopping until another keydown. */
static int heldorder[4],heldcount,apressed,bpressed,bpending;
#include "menu76.h"
static MenuGesture menustate;
static int menu_fd=-1,menu_raw_seen;
extern int ioctl(int,unsigned long,...);
/* Linux evdev ABI: timeval followed by type, code, value. No exclusive grab. */
typedef struct {long sec,usec;H type,code;int value;} MenuInputEvent;
static void menuopen(void){
 int f=open("/tmp/disable_menu_button",0);if(f>=0){close(f);menuactions[0]=menuactions[1]=menuactions[2]=0;}

 int fd=open("/dev/input/event0",2048); /* O_RDONLY | O_NONBLOCK */
 if(fd>=0){B bits[96]={0}; /* EVIOCGBIT(EV_KEY,96) */
  if(ioctl(fd,0x80604521UL,bits)>=0&&(bits[0]&2)&&(bits[103/8]&(1<<(103%8)))&&(bits[28/8]&(1<<(28%8)))){menu_fd=fd;trace("MENU input: evdev observer available; SDL fallback until raw MENU observed");return;}close(fd);}
 trace("MENU input: SDL release/chord fallback");
}
static void menuclose(void){if(menu_fd>=0){close(menu_fd);menu_fd=-1;}}
static void menupoll(void){MenuInputEvent e;while(menu_fd>=0&&!quit&&read(menu_fd,&e,sizeof e)==sizeof e){if(e.type==1){if(e.code==1){menu_raw_seen=1;handoffrequest(menugesture(&menustate,1,e.value,SDL_GetTicks(),menuactions[2]!=0));}else if(menu_raw_seen)menugesture(&menustate,0,e.value,SDL_GetTicks(),menuactions[2]!=0);}else if(e.type==0&&e.code==3){/* SYN_DROPPED: never treat an incomplete gesture as a tap. */menucancel(&menustate);}}}
static U bstarted;
static U repeat_started,repeat_delay;
static void cheatdirection(int k){static const int code[]={273,274,276,275,273,274,276,275};if(mode!=3||cheatvisible)return;if(k==code[cheatseq]){if(++cheatseq==8){cheatvisible=1;cheatseq=0;soundplay(S_CONFIRM);}}else cheatseq=k==code[0]?1:0;}
static void direction_event(int k,int down){int pos=-1;for(int i=0;i<heldcount;i++)if(heldorder[i]==k)pos=i;if(down&&pos>=0)return;if(pos>=0){for(int i=pos;i<heldcount-1;i++)heldorder[i]=heldorder[i+1];heldcount--;}if(down&&heldcount<4)heldorder[heldcount++]=k;}
static int current_direction(void){return heldcount?heldorder[heldcount-1]:0;}
static void reset_repeat(U now){repeat_started=now;repeat_delay=1000;}
static void clear_input(U now){heldcount=heldsprint=sprintblocked=bpending=0;reset_repeat(now);}
static void sleepupdate(U now){if(mode==30&&now-sleepstart>=1500u){mode=0;clear_input(now);}}
static void menu_repeat(U now){if(mode&&current_direction()&&now-repeat_started>=repeat_delay){int old=mode;key(current_direction());if(old!=mode)clear_input(now);else{repeat_started=now;repeat_delay=120;}}}
static void input_event_at(Event e,U now){if(e.type==1&&!e.key.which&&(e.key.state&6)){apressed=bpressed=0;menucancel(&menustate);clear_input(now);} /* SDL_ACTIVEEVENT */
 if(e.type==12){if(active_slot>=0&&mode!=15&&mode!=16&&!(mode>=22&&mode<=25)&&!(mode==18&&helpreturn==15)&&mode!=19&&!(mode==17&&settingsreturn==15))save();quit=1;return;}if(e.type!=2&&e.type!=3)return;int k=e.key.sym;
 /* Dedicated MENU: cooperative save and return to the standalone launcher. */
 if(k==27){if(!menu_raw_seen)handoffrequest(menugesture(&menustate,1,e.type==2?1:0,now,menuactions[2]!=0));return;}
 if(!menu_raw_seen)menugesture(&menustate,0,e.type==2?1:0,now,menuactions[2]!=0);
 /* Leave MENU combinations to the operating system; still process releases. */
 if(menustate.down&&e.type==2){clear_input(now);return;}
 /* B taps interact on release; holding B with movement only sprints. */
 
 if(k==306||k=='b'){
  if(e.type==3){int tap=bpressed&&bpending&&!mode&&now-bstarted<250u;bpressed=bpending=heldsprint=sprintblocked=0;if(tap)key(k);return;}
  if(bpressed)return;bpressed=1;
  if(mode){int old=mode;key(k);if(old!=mode)clear_input(now);return;}
  bstarted=now;bpending=!current_direction();heldsprint=1;sprintblocked=(!g.stamina&&!g.effects[P_ENERGY]);return;
 }
 if(k==32||k=='a'){if(e.type==3){apressed=0;return;}if(apressed)return;apressed=1;}if(k>=273&&k<=276){int previous=current_direction(),count=heldcount;direction_event(k,e.type==2);if(e.type==2&&bpressed)bpending=0;if(e.type==3){if(previous!=current_direction())reset_repeat(now);return;}if(count==heldcount)return; /* ignore duplicate key-down events */
 if(mode){int old=mode;cheatdirection(k);key(k);if(old!=mode)clear_input(now);else reset_repeat(now);}return;}
 if(e.type==2){int old=mode;key(k);if(old!=mode)clear_input(now);}}
#include "display71.h"
#ifndef TEST
int main(int argc,char **argv){for(int i=1;i<argc;i++){const char *a=argv[i];if(a[0]=='-'&&a[1]=='m'&&a[2]>='1'&&a[2]<='3'&&a[3]=='='&&a[4]>='0'&&a[4]<='4'&&!a[5])menuactions[a[2]-'1']=a[4]-'0';}trace("Minicraft for Miyoo Mini v0.79: main");if(SDL_Init(0x20|1)<0){log_add(SDL_GetError());trace(SDL_GetError());return 1;}trace("SDL initialized");Surface*s=displayopen(displayrequest(argc,argv));if(!s){log_add(SDL_GetError());trace(SDL_GetError());SDL_Quit();return 2;}Surface*f=displayframe();if(!f){log_add(SDL_GetError());trace(SDL_GetError());SDL_Quit();return 3;}SDL_ShowCursor(0);settingsload18();scanslots();continue_available=continueslot();mode=15;handoffresume();draw();if(displaypresent(f,s)<0){log_add(SDL_GetError());trace(SDL_GetError());SDL_FreeSurface(f);SDL_Quit();return 4;}trace("First frame displayed");soundinit();menuopen();U step=SDL_GetTicks(),fraction=0;int worldphase=0;while(!quit){int prior_mode=mode;menupoll();Event e;while(!quit&&SDL_PollEvent(&e))input_event_at(e,SDL_GetTicks());if(quit)break;U now=SDL_GetTicks();handoffrequest(menutick(&menustate,now));if(quit)break;sleepupdate(now);menu_repeat(now);if((!prior_mode)!=(!mode)){step=now;fraction=0;} {int count=clockadvance43(&fraction,now-step);step=now;for(int i=0;i<count;i++){if(current_direction()&&!mode)key(current_direction());animtick=(animtick+1)&4095;if(!mode){qticknotice();combatstep();farmtick21();swimstep();mobstep();if(!mode){dropstep();catalogstep();if(!(animtick&15)){questrewards();questnear39();}}if(!mode&&worlddue43(&worldphase)){tick();spawnertick();}}}}draw();if(displaypresent(f,s)<0){log_add(SDL_GetError());trace(SDL_GetError());break;}U spent=SDL_GetTicks()-now;SDL_Delay(spent<16?16-spent:1);}menuclose();soundclose();SDL_FreeSurface(f);SDL_Quit();trace("Exit");return switcher_requested?76+switcher_requested:0;}
#endif
