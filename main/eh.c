#include "eh.h"
#include <math.h>
#include "assets.inc"
#include "voices.inc"
#define MAX_LAYERS 24
#define BG 0xffa5c9fcu
typedef struct { uint32_t *tex; int w,h,group; } Sprite;
typedef struct {
 const Sprite *s;
 int x0,x1,y0,y1,ax,bx,ay,by,u,v,alpha;
} Draw;
static Sprite parts[PARTS];
static Draw scene[MAX_LAYERS];
static int layers,ready,prepared;
static int left[240];
size_t eh_bytes(void){return sizeof packed + sizeof profiles + sizeof rhythms;}
size_t eh_cache(void){return CACHE;}
int eh_count(void){return CLIPS;}
static unsigned rd(const uint8_t *p){return p[0]|((unsigned)p[1]<<8);}
static inline uint32_t rgba(const uint8_t *p){
 unsigned c=rd(p),a=p[2],r=c>>11,g=(c>>5)&63,b=c&31;
 return (a<<24)|(((r*a+15)/31)<<16)|(((g*a+31)/63)<<8)|((b*a+15)/31);
}
int eh_init(void *ram,size_t bytes){
 ready=prepared=0;
 if(!ram||bytes<CACHE||((uintptr_t)ram&3))return -1;
 uint32_t *out=ram; unsigned used=0;
 const uint8_t *p=packed,*end=packed+TABLE;
 for(int i=0;i<PARTS;i++){
  if(end-p<3)return -2;
  Sprite s={out,p[0],p[1],p[2]}; p+=3;
  int n=s.w*s.h;used+=n;
  if(s.w<3||s.h<3||s.group>5||used>CACHE/4)return -2;
  parts[i]=s;
  while(n){
   if(p>=end)return -2;
   unsigned token=*p++;int run=(token&127)+1;
   if(run>n||end-p<(token&128?3:3*run))return -2;
   n-=run;
   if(token&128){
    uint32_t color=rgba(p);p+=3;
    while(run--)*out++=color;
   }else while(run--){*out++=rgba(p);p+=3;}
  }
 }
 if(used!=CACHE/4||p!=end)return -2;
 for(int y=0;y<240;y++){
  int x=0;
  while((239-2*x)*(239-2*x)+(239-2*y)*(239-2*y)>240*240)x++;
  left[y]=x;
 }
 ready=1;return 0;
}
static inline int lo(int a,int b){return a<b?a:b;}
static inline int hi(int a,int b){return a>b?a:b;}
int eh_compose(unsigned clip,uint32_t ms,unsigned mask,int level){
 prepared=0;layers=0;
 if(!ready||clip>=CLIPS||level<EH_SILENT||level>255)return -1;
 const unsigned frame=(ms%EH_MS)/40;
 // Capture the face transform even if the face is hidden in the layer mask.
 float fx=0,fy=0,fa=0; int anchored=0;
 const uint8_t *ix=packed+TABLE+4*(clip*EH_FRAMES+(ms%EH_MS)/40);
 uint32_t pos=rd(ix)|(rd(ix+2)<<16);
 if(pos>=sizeof(packed)-ACTIONS)return -2;
 const uint8_t *p=packed+ACTIONS+pos;
 int n=*p++;
 if(n>MAX_LAYERS||packed+sizeof(packed)-p<n*10)return -2;
 for(;n;n--,p+=10){
  if(p[0]>=PARTS||!p[7]||!p[8])return -2;
  const Sprite *s=parts+p[0];
  if(p[0]==FACE_ID){
   fx=(int16_t)rd(p+1)/64.f;fy=(int16_t)rd(p+3)/64.f;
   fa=(int16_t)rd(p+5)/8192.f;anchored=1;
  }
  if(!(mask&(1u<<s->group)))continue;
  float x=(int16_t)rd(p+1)/64.f,y=(int16_t)rd(p+3)/64.f,angle=(int16_t)rd(p+5)/8192.f;
  float sx=p[7]/128.f,sy=p[8]/128.f,c=cosf(angle),d=sinf(angle);
  if(s->group==3){
   if(clip==EH_NEUTRAL){
    if(level==EH_SILENT){s=parts+REST_ID;sx=sy=1.f;}
    else if(level>=0){s=parts+SPEECH_FIRST+(level*8+127)/255;sx=sy=1.f;}
    // Scripted neutral speech passes through byte-for-byte from v1.4.
   }else if(level!=EH_SILENT){
    if(!anchored)return -2;
    const uint8_t *profile=profiles[clip],*key=rhythms[profile[1]]+frame*2;
    const unsigned jaw=level<0?key[0]:(level*8+127)/255;
    s=parts+profile[0]+jaw;
    sx=(profile[2]/128.f)*(level<0?key[1]/128.f:1.f);sy=profile[3]/128.f;
    c=cosf(fa);d=sinf(fa);
    x=fx+c*ANCHOR_X-d*ANCHOR_Y;
    y=fy+d*ANCHOR_X+c*ANCHOR_Y;
   }
  }
  int rx=(int)((fabsf(c)*s->w*sx+fabsf(d)*s->h*sy)*.5f)+2;
  int ry=(int)((fabsf(d)*s->w*sx+fabsf(c)*s->h*sy)*.5f)+2;
  // Inverse affine transform in Q12. Only evaluated once per sprite.
  Draw *a=scene+layers++;
  a->s=s;a->x0=hi(0,(int)x-rx);a->x1=lo(240,(int)x+rx);
  a->y0=hi(0,(int)y-ry);a->y1=lo(240,(int)y+ry);
  a->ax=lroundf(c*4096/sx);a->bx=lroundf(d*4096/sx);
  a->ay=lroundf(-d*4096/sy);a->by=lroundf(c*4096/sy);
  a->u=lroundf((s->w-1)*2048+(.5f-x)*a->ax+(.5f-y)*a->bx);
  a->v=lroundf((s->h-1)*2048+(.5f-x)*a->ay+(.5f-y)*a->by);
  a->alpha=p[9]+(p[9]>=128);
 }
 prepared=1;return 0;
}
int eh_prepare(unsigned clip,uint32_t ms,unsigned mask){
 return eh_compose(clip,ms,mask,clip==EH_NEUTRAL?EH_SCRIPTED:EH_SILENT);
}
int eh_prepare_talk(uint32_t ms,unsigned mask,uint8_t level){
 return eh_compose(EH_NEUTRAL,ms,mask,level);
}
#define RB 0x00ff00ffu
static inline uint32_t mix(uint32_t a,uint32_t b,unsigned f){
 unsigned i=256-f;
 uint32_t r=(((a&RB)*i+(b&RB)*f+0x800080u)>>8)&RB;
 uint32_t g=(((a>>8)&RB)*i+((b>>8)&RB)*f+0x800080u)&(RB<<8);
 return r|g;
}
static inline uint32_t sample(const uint32_t *t,int w,unsigned u,unsigned v){
 const uint32_t *p=t+(v>>12)*w+(u>>12);
 unsigned fx=(u>>4)&255,fy=(v>>4)&255;
 if(!(fx|fy))return *p;
 // Identical 2x2 areas need no filtering.
 uint32_t a=p[0],b=p[1],c=p[w],d=p[w+1];
 if(!((a^b)|(a^c)|(a^d)))return a;
 return mix(mix(a,b,fx),mix(c,d,fx),fy);
}
int eh_rows(uint16_t *dst,unsigned top,unsigned count){
 if(!prepared||!dst||top>=240||count>240-top)return -1;
 uint32_t line[240];
 for(int y=(int)top;y<(int)(top+count);y++){
  for(int i=0;i<240;i++)line[i]=BG;
  for(int j=0;j<layers;j++){
   const Draw *a=&scene[j];
   if(y<a->y0||y>=a->y1)continue;
   const Sprite *s=a->s;
   int x=hi(left[y],a->x0),stop=lo(240-left[y],a->x1);
   int u=a->u+a->ax*x+a->bx*y,v=a->v+a->ay*x+a->by*y;
   unsigned umax=(s->w-1)*4096,vmax=(s->h-1)*4096;
   for(;x<stop;x++,u+=a->ax,v+=a->ay){
    if((unsigned)u>=umax||(unsigned)v>=vmax)continue;
    uint32_t src=sample(s->tex,s->w,u,v);
    if(!src)continue;
    if(a->alpha<256)src=mix(0,src,a->alpha);
    unsigned alpha=src>>24;
    if(alpha==255)line[x]=src;
    else if(alpha)line[x]=src+mix(line[x],0,alpha+(alpha>=128));
   }
  }
  for(int i=0;i<240;i++){
   uint32_t z=line[i];
   *dst++=(uint16_t)(((z>>8)&0xf800)|((z>>5)&0x7e0)|((z>>3)&31));
  }
 }
 return 0;
}
