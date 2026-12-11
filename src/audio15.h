/* Original Java WAV assets, stored as 22050 Hz mono PCM; resampled to stereo at playback. Audio is optional on startup. */
enum {S_SELECT,S_CONFIRM,S_CRAFT,S_PICKUP,S_PLAYERHURT,S_MONSTERHURT,S_DEATH,S_BOSSDEATH,S_FUSE,S_EXPLODE,S_QUEST};
static int music_enabled=1;static int sfx_enabled=1;static int sfx_volume=100,music_volume=100;
#ifndef TEST
typedef struct {int freq;H format;B channels,silence;H samples,padding;U size;void (*callback)(void*,B*,int);void*userdata;} AudioSpec;
extern int SDL_InitSubSystem(U),SDL_OpenAudio(AudioSpec*,AudioSpec*);extern void SDL_CloseAudio(void),SDL_PauseAudio(int),SDL_LockAudio(void),SDL_UnlockAudio(void);
static const int soundlen[]={687,2428,2372,687,1196,1179,18310,23270,62419,18528,22050};
static const char*soundfiles[]={"sound/select.pcm","sound/confirm.pcm","sound/craft.pcm","sound/pickup.pcm","sound/playerhurt.pcm","sound/monsterhurt.pcm","sound/death.pcm","sound/bossdeath.pcm","sound/fuse.pcm","sound/explode.pcm","sound/quest.pcm"};
static short soundpool[153126];static short *const pcm[11]={soundpool+0,soundpool+687,soundpool+3115,soundpool+5487,soundpool+6174,soundpool+7370,soundpool+8549,soundpool+26859,soundpool+50129,soundpool+112548,soundpool+131076};static int loaded[11],audioready;
static struct {int id,pos;} voices[8];
#define MUSIC_SAMPLES 352800
static short music_pcm[MUSIC_SAMPLES];
static int music_loaded,music_pos;
static void audiocallback(void*u,B*stream,int len){(void)u;short*out=(short*)stream;for(int i=0;i<len;i++)stream[i]=0;for(int i=0;i<len/4;i++){int sample=0;if(music_enabled&&music_loaded){int p=music_pos>>1,n=(p+1)%MUSIC_SAMPLES;int a=music_pcm[p],b=music_pcm[n];sample=(music_pos&1?(a+b)/2:a)*music_volume/100;if(++music_pos>=MUSIC_SAMPLES*2)music_pos=0;}for(int v=0;v<8;v++){int id=voices[v].id;if(id>=0){int p=voices[v].pos>>1;int n=p+1<soundlen[id]?p+1:p;int a=pcm[id][p],b=pcm[id][n];sample+=(voices[v].pos&1?(a+b)/2:a)*sfx_volume/200;if(++voices[v].pos>=soundlen[id]*2)voices[v].id=-1;}}short value=sample>32767?32767:sample< -32768?-32768:sample;out[i*2]=out[i*2+1]=value;}}
static void audio_number(char*b,int n){char t[12];int k=0;do{t[k++]='0'+n%10;n/=10;}while(n&&k<11);int i=0;while(k)b[i++]=t[--k];b[i]=0;}
static void audio_logspec(const AudioSpec*s){char b[12];trace("Audio frequency:");audio_number(b,s->freq);trace(b);trace("Audio channels:");audio_number(b,s->channels);trace(b);trace("Audio format (decimal):");audio_number(b,s->format);trace(b);trace("Audio buffer samples:");audio_number(b,s->samples);trace(b);}
static void soundinit(void){music_pos=0;int mf=open("sound/music.pcm",0);music_loaded=0;if(mf>=0){int n=read(mf,music_pcm,sizeof music_pcm);close(mf);music_loaded=n==sizeof music_pcm;}if(!music_loaded){log_add("Music asset unavailable");trace("Music asset unavailable");}for(int i=0;i<11;i++){int f=open(soundfiles[i],0);if(f>=0){int n=read(f,pcm[i],soundlen[i]*2);close(f);loaded[i]=n==soundlen[i]*2;}if(!loaded[i]){log_add("Audio asset unavailable:");trace("Audio asset unavailable:");log_add(soundfiles[i]);trace(soundfiles[i]);}}for(int i=0;i<8;i++)voices[i].id=-1;AudioSpec want={44100,0x8010,2,0,1024,0,0,audiocallback,0},got={0};trace("Requested audio:");audio_logspec(&want);if(SDL_InitSubSystem(0x10)<0){log_add(SDL_GetError());trace(SDL_GetError());log_add("Audio unavailable; continuing silently");trace("Audio unavailable; continuing silently");return;}if(SDL_OpenAudio(&want,&got)<0){log_add(SDL_GetError());trace(SDL_GetError());log_add("Audio unavailable; continuing silently");trace("Audio unavailable; continuing silently");return;}trace("Accepted audio:");audio_logspec(&got);if(got.freq!=44100||got.channels!=2||got.format!=0x8010){log_add("Unsupported accepted audio format; continuing silently");trace("Unsupported accepted audio format; continuing silently");SDL_CloseAudio();return;}audioready=1;SDL_PauseAudio(0);trace("Audio initialized");}
static void soundplay(int id){if(!sfx_enabled||!audioready||id<0||id>=11||!loaded[id])return;SDL_LockAudio();int i;for(i=0;i<8;i++)if(voices[i].id<0)break;if(i==8)i=0;voices[i].id=id;voices[i].pos=0;SDL_UnlockAudio();}
static void sfx_toggle18(void){if(audioready)SDL_LockAudio();sfx_enabled=!sfx_enabled;if(!sfx_enabled)for(int i=0;i<8;i++)voices[i].id=-1;if(audioready)SDL_UnlockAudio();}
static void music_toggle(void){if(audioready)SDL_LockAudio();music_enabled=!music_enabled;music_pos=0;if(audioready)SDL_UnlockAudio();}
static void volume21(int music,int delta){if(audioready)SDL_LockAudio();int *v=music?&music_volume:&sfx_volume;*v+=delta;if(*v<0)*v=0;if(*v>100)*v=100;if(audioready)SDL_UnlockAudio();}
static void soundclose(void){if(audioready){SDL_CloseAudio();audioready=0;}}
#else
static void volume21(int music,int delta){int*v=music?&music_volume:&sfx_volume;*v+=delta;if(*v<0)*v=0;if(*v>100)*v=100;}
static int test_sound_count[11];
static void soundplay(int id){if(sfx_enabled&&id>=0&&id<11)test_sound_count[id]++;}
static void sfx_toggle18(void){sfx_enabled=!sfx_enabled;}
static void music_toggle(void){music_enabled=!music_enabled;}
#endif
