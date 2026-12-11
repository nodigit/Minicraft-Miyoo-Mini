static int obtainableitem(int id){return id>=0&&id<ITEM_COUNT&&id!=I_POWER_GLOVE&&id!=I_HOLE&&id!=I_PATH&&id!=I_FARMLAND&&id!=I_LAVA&&id!=I_WATER;}
/* Compact slot model: stackable items have 100 per slot; individual equipment is represented by a stable per-item ordinal and sparse condition records. */
static int furnitureitem(int id);
static int fishlevel(int id){return id==I_WOOD_FISHING_ROD?0:id==I_IRON_FISHING_ROD?1:id==I_GOLD_FISHING_ROD?2:id==I_GEM_FISHING_ROD?3:-1;}
static int conditioncap(int id){if(id==I_WATERING_CAN)return 1801;int f=fishlevel(id);if(f>=0){static const int caps[]={34,102,136,170};return caps[f];}int d=maxdur(id);return d?d:armorcap(id);}
static int stackcap(int id){if(conditioncap(id)||furnitureitem(id)||id==I_BOOK||id==I_ANTIDIOUS||id==I_WATERING_CAN||id==I_WOOD_FISHING_ROD||id==I_IRON_FISHING_ROD||id==I_GOLD_FISHING_ROD||id==I_GEM_FISHING_ROD)return 1;return 100;}
static int itemcount(int id){if(!obtainableitem(id))return 0;return g.invqty[id];}
static int bagslots(const H*q){int n=0;for(int id=0;id<ITEM_COUNT;id++){if(!obtainableitem(id)||!q[id])continue;int c=stackcap(id);n+=(q[id]+c-1)/c;}return n;}
static int bagroomcap(const H*q,int id,int capacity){if(!obtainableitem(id))return 0;int cap=stackcap(id),used=bagslots(q),left=capacity-used;if(left<0)left=0;int n=left*cap;if(q[id]%cap)n+=cap-q[id]%cap;if(n>9999-q[id])n=9999-q[id];return n;}
static int bagroom(const H*q,int id){return bagroomcap(q,id,BAGCAP);}
static int itemlimit(int id){if(!obtainableitem(id))return 0;return itemcount(id)+bagroom(g.invqty,id);}
static int wearvalid(const H*q,const WearRecord*w){for(int i=0;i<WEARMAX;i++){if(!w[i].id)continue;int id=w[i].id-1;if(id<0||id>=ITEM_COUNT||!conditioncap(id)||w[i].index>=q[id]||!w[i].value||w[i].value>conditioncap(id))return 0;for(int j=0;j<i;j++)if(w[j].id==w[i].id&&w[j].index==w[i].index)return 0;}return 1;}
static int getcond(const WearRecord*w,int id,int index){int cap=conditioncap(id);if(!cap)return 0;for(int i=0;i<WEARMAX;i++)if(w[i].id==id+1&&w[i].index==index)return w[i].value;return cap;}
static int displaycap(int id){return id==I_WATERING_CAN?1800:conditioncap(id);}
static int displaycond(const WearRecord*w,int id,int index){int c=getcond(w,id,index);return id==I_WATERING_CAN?1801-c:c;}
static int setcond(WearRecord*w,int id,int index,int value){int cap=conditioncap(id),free=-1;if(!cap||value<1||value>cap||index<0||index>9999)return 0;for(int i=0;i<WEARMAX;i++){if(w[i].id==id+1&&w[i].index==index){if(value==cap)w[i].id=0;else w[i].value=value;return 1;}if(!w[i].id&&free<0)free=i;}if(value==cap)return 1;if(free<0)return 0;w[free]=(WearRecord){id+1,index,value};return 1;}
static void removecond(WearRecord*w,int id,int index,int n){for(int i=0;i<WEARMAX;i++)if(w[i].id==id+1){if(w[i].index>=index&&w[i].index<index+n)w[i].id=0;else if(w[i].index>=index+n)w[i].index-=n;}}
static int heldid(void){int t=toolidx(g.equip);return t>=0?toolitems[t]:g.active-1;}
/* Order of first acquisition among currently owned item types. Zero terminates. */
static int invordervalid(void){B seen[ITEM_COUNT]={0};int end=0;for(int i=0;i<ITEM_COUNT;i++){int v=invorder[i];if(!v){end=1;continue;}if(end||v>ITEM_COUNT||seen[v-1])return 0;seen[v-1]=1;}return 1;}
static void invorderupdate(int id){int i=0;while(i<ITEM_COUNT&&invorder[i]&&invorder[i]!=id+1)i++;if(itemcount(id)){if(i<ITEM_COUNT&&!invorder[i])invorder[i]=id+1;}else if(i<ITEM_COUNT&&invorder[i]){for(;i+1<ITEM_COUNT;i++)invorder[i]=invorder[i+1];invorder[i]=0;}}
static void syncmirror(int id){invorderupdate(id);mirrorqty(id,g.invqty[id]);g.durability[id]=g.invqty[id]&&maxdur(id)?getcond(g.invwear,id,heldid()==id?g.heldslot:0):0;}
static void inventory_sync_all(void){for(int id=0;id<ITEM_COUNT;id++)syncmirror(id);}
static int bagaddcap(H*q,WearRecord*w,int id,int n,int condition,int enforce,int capacity){if(!obtainableitem(id)||n<=0)return 0;int room=enforce?bagroomcap(q,id,capacity):9999-q[id];if(n>room)n=room;if(n<=0)return 0;int count=q[id],cap=conditioncap(id);if(cap&&condition&&condition!=cap){int added=0;for(;added<n;added++)if(!setcond(w,id,count+added,condition))break;n=added;}q[id]+=n;return n;}
static int bagadd(H*q,WearRecord*w,int id,int n,int condition,int enforce){return bagaddcap(q,w,id,n,condition,enforce,BAGCAP);}
static int chestadd(H*q,WearRecord*w,int id,int n,int condition,int enforce){return bagaddcap(q,w,id,n,condition,enforce,CHESTCAP);}
static int bagremove(H*q,WearRecord*w,int id,int index,int n){if(id<0||id>=ITEM_COUNT||index<0||index>=q[id]||n<=0)return 0;if(n>q[id]-index)n=q[id]-index;removecond(w,id,index,n);q[id]-=n;return n;}
static void questacquire(int id);
static int invadd(int id,int n,int condition,int enforce){int got=bagadd(g.invqty,g.invwear,id,n,condition,enforce);if(id>=0&&id<ITEM_COUNT)syncmirror(id);if(got)questacquire(id);return got;}
static int invremove(int id,int index,int n){int got=bagremove(g.invqty,g.invwear,id,index,n);if(got&&heldid()==id){if(stackcap(id)>1&&g.invqty[id]){if(g.heldslot>=g.invqty[id])g.heldslot=(g.invqty[id]-1)/stackcap(id)*stackcap(id);}else if(g.heldslot>=index&&g.heldslot<index+got){g.active=0;g.equip=HAND;g.heldslot=0;g.fishwait=0;}else if(g.heldslot>=index+got)g.heldslot-=got;}if(id>=0&&id<ITEM_COUNT)syncmirror(id);return got;}
/* Absolute setter is reserved for test setup and explicit removal, not reward acquisition. */
static void itemset(int id,int n){if(id<0||id>=ITEM_COUNT)return;if(!obtainableitem(id))n=0;if(n<0)n=0;if(n>9999)n=9999;int old=itemcount(id);if(n<old)invremove(id,n,old-n);else if(n>old)invadd(id,n-old,0,0);}
static int itemgain(int id,int n){if(n>0)return invadd(id,n,0,1);if(n<0){int index=0;if(heldid()==id)index=g.heldslot;int count=itemcount(id);if(index>=count)index=0;int removed=invremove(id,index,-n);if(removed< -n)removed+=invremove(id,0,-n-removed);return -removed;}return 0;}
static void equipinstance(int id,int index){if(id<0||index<0||index>=itemcount(id)||consumable50(id))return;int old=heldid();if(old!=id||g.heldslot!=index)g.fishwait=0;int t=itemtool(id);if(t>=0){g.equip=toolcode(t);g.active=0;}else{g.equip=HAND;g.active=id+1;}g.heldslot=index;if(old>=0&&old!=id)syncmirror(old);syncmirror(id);}
static void equipcatalog(int id){equipinstance(id,0);}
static void wearitem(int id){if(id<0||!maxdur(id)||!itemcount(id))return;int index=heldid()==id?g.heldslot:0;int d=getcond(g.invwear,id,index);if(d<=1){invremove(id,index,1);notice("TOOL BROKE");}else {if(!setcond(g.invwear,id,index,d-1)){notice("DURABILITY STORAGE FULL");return;}syncmirror(id);}}
static int slotcount(int qty,int id){int cap=stackcap(id);return (qty+cap-1)/cap;}
static int slotqty(int qty,int id,int slot){int cap=stackcap(id),n=qty-slot*cap;return n<cap?n:cap;}
static int slotindex(int id,int slot){return slot*stackcap(id);}
