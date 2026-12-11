/* Native-port MENU gestures, matching Onion's 700ms hold and 300ms double window.
   Returns gesture 1=single, 2=long, 3=double, never an OS action directly. */
typedef struct {int down,chord,pending; unsigned started;} MenuGesture;
static int menutick(MenuGesture *m,unsigned now){
 if(m->down&&!m->chord&&now-m->started>=700){m->chord=1;m->pending=0;return 2;}
 if(!m->down&&m->pending&&now-m->started>=300){m->pending=0;return 1;}
 return 0;
}
static int menugesture(MenuGesture *m,int menu,int value,unsigned now,int double_enabled){
 if(!menu){if(value==1){if(m->down)m->chord=1;m->pending=0;}return 0;}
 if(value==1){if(m->down)return 0;int twice=m->pending&&now-m->started<300;m->pending=0;m->down=1;m->chord=twice;m->started=now;return twice?3:0;}
 if(value==0&&m->down){m->down=0;if(m->chord){m->chord=0;return 0;}if(now-m->started>=700)return 2;if(double_enabled){m->pending=1;return 0;}return 1;}
 return 0;
}
static void menucancel(MenuGesture *m){if(m->down)m->chord=1;m->pending=0;}
