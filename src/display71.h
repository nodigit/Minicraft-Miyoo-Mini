/* Preserve the logical 320x240 renderer and its exact 640x480 output.
 * Scale only the presentation buffer when a 560p SDL surface is available. */
#define DISPLAY_MAX_W 752
#define DISPLAY_MAX_H 560
static H displaypixels[DISPLAY_MAX_W*DISPLAY_MAX_H];
static H displayx[DISPLAY_MAX_W], displayy[DISPLAY_MAX_H];
static int displayw=640,displayh=480;
static int displaymatch(const char *s,const char *prefix){while(*prefix)if(*s++!=*prefix++)return 0;return 1;}
static int displayparse(const char *s){
 /* sysfs mode strings may have a U:/D:/S: prefix; virtual_size uses comma. */
 if(s[0]&&s[1]==':')s+=2;
 if(displaymatch(s,"752x560")||displaymatch(s,"752,560"))return 752;
 if(displaymatch(s,"750x560")||displaymatch(s,"750,560"))return 750;
 /* Virtual framebuffer height may include multiple pages. */
 if(displaymatch(s,"752,1120")||displaymatch(s,"752,1680"))return 752;
 if(displaymatch(s,"750,1120")||displaymatch(s,"750,1680"))return 750;
 return 0;
}
static int displayfile(const char *path){char buf[96]={0};int fd=open(path,0);if(fd<0)return 0;int n=read(fd,buf,sizeof(buf)-1);close(fd);return n>0?displayparse(buf):0;}
static int displayrequest(int argc,char **argv){
 for(int i=1;i<argc;i++){
  if(displaymatch(argv[i],"--display=640x480"))return 640;
  if(displaymatch(argv[i],"--display=752x560"))return 752;
  if(displaymatch(argv[i],"--display=750x560"))return 750;
 }
 int w=displayfile("/sys/class/graphics/fb0/mode");
 if(!w)w=displayfile("/sys/class/graphics/fb0/virtual_size");
 if(!w)w=displayfile("/sys/class/graphics/fb0/modes");
 return w?w:640;
}
static void displaymap(int w,int h){
 displayw=w;displayh=h;
 /* Center-sampled nearest neighbor, logical pixels expanded to the original
  * doubled buffer. No division in the per-frame scaling loop. */
 for(int x=0,k=0,a=320;x<w;x++,a+=640){while(a>=2*w){a-=2*w;k++;}displayx[x]=(H)(2*k);}
 for(int y=0,k=0,a=240;y<h;y++,a+=480){while(a>=2*h){a-=2*h;k++;}displayy[y]=(H)(2*k);}
}
static void displayscale(void){
 if(displayw==640&&displayh==480)return;
 for(int y=0;y<displayh;y++){
  H *dst=displaypixels+y*displayw;
  if(y&&displayy[y]==displayy[y-1]){const H *prev=dst-displayw;for(int x=0;x<displayw;x++)dst[x]=prev[x];}
  else {const H *src=pixels+displayy[y]*640;for(int x=0;x<displayw;x++)dst[x]=src[displayx[x]];}
 }
}
#ifndef TEST
/* SDL 1.2 public SDL_Surface prefix (flags, format, w, h). */
struct Surface {U flags;void *format;int w,h;};
static int displayvalid(int w,int h){return (w==640&&h==480)||((w==750||w==752)&&h==560);}
static Surface *displayopen(int requested){
 int candidates[3]={requested,requested==752?750:752,640};
 int count=requested==640?1:3;
 for(int i=0;i<count;i++){
  int w=candidates[i];Surface *s=SDL_SetVideoMode(w,w==640?480:560,16,0);
  if(!s){trace(SDL_GetError());continue;}
  Surface *p=s;
  if(!displayvalid(p->w,p->h)){trace("Unsupported SDL surface size");continue;}
  if(i<count-1&&w!=640&&p->w==640)continue;
  displaymap(p->w,p->h);
  trace(p->w==752?"Display: 752x560":p->w==750?"Display: 750x560":"Display: 640x480");
  return s;
 }
 return 0;
}
static Surface *displayframe(void){return SDL_CreateRGBSurfaceFrom(displayw==640?pixels:displaypixels,displayw,displayh,16,displayw*2,0xf800,0x07e0,0x001f,0);}
static int displaypresent(Surface *f,Surface *s){displayscale();return SDL_UpperBlit(f,0,s,0)<0||SDL_Flip(s)<0?-1:0;}
#endif
