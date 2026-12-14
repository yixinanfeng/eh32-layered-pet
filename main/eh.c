#include "eh.h"
#include <math.h>
#include "assets.inc"
#include "voices.inc"
#include "rig.inc"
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
static int hold_ms=-1;
void eh_hold_pose(int ms){hold_ms=ms;}
static int left[240];
size_t eh_bytes(void){return sizeof packed + sizeof profiles + sizeof rhythms + sizeof lid_offsets;}
size_t eh_cache(void){return CACHE;}
int eh_count(void){return CLIPS;}
static unsigned rd(const uint8_t *p){return p[0]|((unsigned)p[1]<<8);}
static inline uint32_t rgba(const uint8_t *p){
 unsigned c=rd(p),a=p[2],r=c>>11,g=(c>>5)&63,b=c&31;
 return (a<<24)|(((r*a+15)/31)<<16)|(((g*a+31)/63)<<8)|((b*a+15)/31);
}
int eh_init(void *ram,size_t bytes){
 eh_refresh_reset();hold_ms=-1;ready=prepared=0;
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
typedef struct { const Sprite *s; float x,y,r,sx,sy; int alpha; } Pose;
static Pose src[MAX_LAYERS],dst[MAX_LAYERS];
static int follow=1,aperture;
int eh_aperture(void){return aperture;}
void eh_follow(int enabled){follow=!!enabled;}
static int decode(Pose *out,unsigned clip,uint32_t ms,unsigned mask,int level){
 if(!ready||clip>=CLIPS||level<EH_SILENT||level>255)return -1;
 int count=0;
 const unsigned frame=(ms%EH_MS)/40;
 // Capture the face transform even if the face is hidden in the layer mask.
 float fx=0,fy=0,fa=0; int anchored=0;
 const unsigned pose=hold_ms<0?frame:(unsigned)(hold_ms%EH_MS)/40;
 const uint8_t *ix=packed+TABLE+4*(clip*EH_FRAMES+pose);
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
    else if(hold_ms>=0){s=parts+SPEECH_FIRST+rhythms[0][frame*2];sx=rhythms[0][frame*2+1]/128.f;sy=1.f;}
    // Scripted neutral speech passes through byte-for-byte from v1.4.
   }else if(level!=EH_SILENT){
    if(!anchored)return -2;
    const uint8_t *profile=profiles[clip],*key=rhythms[profile[1]]+frame*2;
    const unsigned jaw=level<0?key[0]:(level*8+127)/255;
    s=parts+profile[0]+jaw;
    sx=(profile[2]/128.f)*(level<0?key[1]/128.f:1.f);sy=profile[3]/128.f;
    angle=fa;c=cosf(fa);d=sinf(fa);
    x=fx+c*ANCHOR_X-d*ANCHOR_Y;
    y=fy+d*ANCHOR_X+c*ANCHOR_Y;
   }
  }
  if(!follow && p[0]==ID_body){x=BODY_X;y=BODY_Y;angle=0.f;}
  out[count++]=(Pose){s,x,y,angle,sx,sy,p[9]};
 }
 return count;
}
static void emit(Pose v,unsigned mask){
 const Sprite *s=v.s;
 if(v.alpha<=0 || !(mask&(1u<<s->group)))return;
 if(s->group==3 && s>=parts+SPEECH_FIRST)aperture=(int)(s-parts-SPEECH_FIRST)%9;
 const float x=v.x,y=v.y,sx=v.sx,sy=v.sy,c=cosf(v.r),d=sinf(v.r);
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
  a->alpha=v.alpha+(v.alpha>=128);
}
static inline float ease(float x){return x<=0?0:x>=1?1:x*x*(3-2*x);}
static inline float lerp(float a,float b,float u){return a+(b-a)*u;}
static int slot(const Sprite *s){
 int id=(int)(s-parts);
 if(s->group==3)return PARTS;
 if(id>=ID_Lup_4&&id<=ID_Lwink)return PARTS+1;
 if(id>=ID_Rup_4&&id<=ID_Rmad)return PARTS+2;
 return id;
}
static Pose between(Pose a,Pose b,float u){
 Pose v=u<.5f?a:b;
 v.x=lerp(a.x,b.x,u);v.y=lerp(a.y,b.y,u);v.r=lerp(a.r,b.r,u);
 v.sx=lerp(a.sx,b.sx,u);v.sy=lerp(a.sy,b.sy,u);
 v.alpha=(int)lroundf(lerp(a.alpha,b.alpha,u));return v;
}
// Change eye artwork behind a blink. Substitute a single lid; never stack two faces.
static void blink(Pose *eye,const Pose *head,int side,float close){
 const int first=side?ID_Rlid1:ID_Llid1,id=(int)(eye->s-parts);
 int old=id>=first && id<first+9?id-first+1:0;
 if(id<first+9 || close>.88f){
  int stage=(int)lroundf(lerp(old,9,close));
  if(stage<1)return;
  const int16_t *anchor=lid_offsets[side][stage-1];
  float dx=anchor[0]/64.f,dy=anchor[1]/64.f,c=cosf(head->r),d=sinf(head->r);
  *eye=(Pose){parts+first+stage-1,head->x+c*dx-d*dy,head->y+d*dx+c*dy,head->r,1,1,255};
 }else{
  float squeeze=(id==ID_Lsleep||id==ID_Rsleep||id==ID_Lhappy||id==ID_Rhappy||id==ID_Lwink)?.26f:.78f;
  eye->sy*=1.f-squeeze*close;
  eye->y+=close*3.f;
 }
}
static Pose *find_pose(Pose *poses,int n,int key){
 for(int j=0;j<n;j++)if(slot(poses[j].s)==key)return poses+j;
 return NULL;
}
int eh_transition(unsigned from,unsigned to,uint32_t ms,unsigned mask,int speech,unsigned elapsed){
 prepared=layers=aperture=0;
 if(from>=CLIPS||to>=CLIPS)return -1;
 if(from==to||elapsed==0||elapsed>=EH_BLEND_MS){
  const unsigned mood=elapsed==0?from:to;
  int n=decode(src,mood,ms,mask,speech);
  if(n<0)return n;
  for(int i=0;i<n;i++)emit(src[i],mask);
 }else{
  const float t=elapsed/(float)EH_BLEND_MS,u=ease(t);
  const int forward=t<.5f;
  Pose *a=forward?src:dst,*b=forward?dst:src;
  const int na=decode(a,forward?from:to,ms,EH_ALL,speech);
  const int nb=decode(b,forward?to:from,ms,EH_ALL,speech);
  if(na<0||nb<0)return -2;
  Pose *ha=find_pose(a,na,FACE_ID),*hb=find_pose(b,nb,FACE_ID);
  if(!ha||!hb)return -2;
  const float f=forward?u:1.f-u,dist=forward?t:1.f-t;
  Pose head=between(*ha,*hb,f);
  const float closing=ease((dist-.10f)/.36f);
  for(int i=0;i<na;i++){
   Pose v=a[i];int key=slot(v.s);
   Pose *other=find_pose(b,nb,key);
   if((v.s->group==4 && key!=ID_book)||!other){
    // One-sided decorations retire before the opposite decoration appears.
    v.alpha=(int)lroundf(v.alpha*(1.f-ease(dist*2)));
    if(key==ID_Lbrow||key==ID_Rbrow){v.x+=head.x-ha->x;v.y+=head.y-ha->y;}
   }else{
    v=between(a[i],*other,f);v.s=a[i].s;
    if(key==PARTS+1||key==PARTS+2){
     // Each atlas crop has a different local origin. Keep the selected eye attached.
     v.x=a[i].x+head.x-ha->x;v.y=a[i].y+head.y-ha->y;
     v.r=a[i].r+head.r-ha->r;v.sx=a[i].sx;v.sy=a[i].sy;
     blink(&v,&head,key-PARTS-1,closing);
    }else if(key==PARTS){
     int id=(int)(a[i].s-parts),dstid=(int)(other->s-parts);
     if(speech!=EH_SILENT && id>=SPEECH_FIRST && dstid>=SPEECH_FIRST){
      int jaw=(id-SPEECH_FIRST)%9,end=(dstid-SPEECH_FIRST)%9;
      v.s=parts+id-jaw+(int)lroundf(lerp(jaw,end,f));
     }else if(id!=dstid){
      // Change mouth silhouettes at a brief closed-mouth beat.
      int open=(id==ID_laugh||id==ID_oh);
      v.sy*=1.f-closing*(open?.87f:.32f);
      if(closing>.92f){v.s=parts+REST_ID;v.sx=v.sy=1;v.x=head.x;v.y=head.y+41.5f;}
     }
    }
   }
   emit(v,mask);
  }
 }
 prepared=1;return 0;
}
int eh_compose(unsigned clip,uint32_t ms,unsigned mask,int level){
 return eh_transition(clip,clip,ms,mask,level,0);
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
static int region(uint16_t *dst,unsigned top,unsigned count,int x0,int x1){
 if(!prepared||!dst||top>=240||count>240-top)return -1;
 uint32_t line[240];
 for(int y=(int)top;y<(int)(top+count);y++){
  for(int i=x0;i<x1;i++)line[i]=BG;
  for(int j=0;j<layers;j++){
   const Draw *a=&scene[j];
   if(y<a->y0||y>=a->y1)continue;
   const Sprite *s=a->s;
   int x=hi(x0,hi(left[y],a->x0)),stop=lo(x1,lo(240-left[y],a->x1));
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
  for(int i=x0;i<x1;i++){
   uint32_t z=line[i];
   *dst++=(uint16_t)(((z>>8)&0xf800)|((z>>5)&0x7e0)|((z>>3)&31));
  }
 }
 return 0;
}
int eh_rows(uint16_t *dst,unsigned top,unsigned count){
 return region(dst,top,count,0,EH_W);
}
// Damage has two stages. Find candidate bounds by exact comparison of the draw lists,
// then compare RGB565 pixels to remove transparent padding and unchanged subpixel areas.
static Draw previous[MAX_LAYERS];
static int oldcount,valid,full,begin_x[EH_BANDS],end_x[EH_BANDS];
static unsigned done_mask;
static uint16_t *shadow;
void eh_refresh_reset(void){valid=0;oldcount=0;done_mask=0;shadow=NULL;}
static int same(const Draw *a,const Draw *b){
 return a->s==b->s&&a->x0==b->x0&&a->x1==b->x1&&a->y0==b->y0&&a->y1==b->y1&&
        a->ax==b->ax&&a->ay==b->ay&&a->bx==b->bx&&a->by==b->by&&
        a->u==b->u&&a->v==b->v&&a->alpha==b->alpha;
}
static void damage(const Draw *p){
 for(int b=0;b<EH_BANDS;b++)if(p->y1>b*EH_STRIP&&p->y0<(b+1)*EH_STRIP){
  begin_x[b]=lo(begin_x[b],(p->x0&~1));end_x[b]=hi(end_x[b],(p->x1+1)&~1);
 }
}
void eh_refresh_begin(uint16_t *history){
 full=!history||history!=shadow||!valid||done_mask!=((1u<<EH_BANDS)-1);
 done_mask=0;shadow=history;valid=prepared;
 for(int i=0;i<EH_BANDS;i++){begin_x[i]=full?0:EH_W;end_x[i]=full?EH_W:0;}
 if(!full){
  int i=0,last=layers,old=oldcount;
  while(i<last&&i<old&&same(scene+i,previous+i))++i;
  while(last>i&&old>i&&same(scene+last-1,previous+old-1)){--last;--old;}
  for(int k=i;k<last;k++)damage(scene+k);
  for(int k=i;k<old;k++)damage(previous+k);
 }
 for(int i=0;i<layers;i++)previous[i]=scene[i];
 oldcount=layers;
}
int eh_patch(uint16_t *out,unsigned band,EHRect *r){
 if(!valid||!prepared||!out||!r||band>=EH_BANDS||(done_mask&(1u<<band)))return -1;
 done_mask|=1u<<band;
 *r=(EHRect){0,0,0,0};
 int x0=begin_x[band],n=end_x[band]-x0,y0=band*EH_STRIP;
 if(n<=0)return 0;
 if(region(out,y0,EH_STRIP,x0,x0+n))return -1;
 int l=0,u=0,h=EH_STRIP,right=n;
 if(!full){
  l=n;u=EH_STRIP;h=right=0;
  for(int y=0;y<EH_STRIP;y++){
   const uint16_t *old=shadow+(y0+y)*EH_W+x0,*cur=out+y*n;
   int x=0,e=n;
   while(x<n&&old[x]==cur[x])++x;
   if(x==n)continue;
   while(e>x&&old[e-1]==cur[e-1])--e;
   l=lo(l,x);right=hi(right,e);u=lo(u,y);h=y+1;
  }
  if(!h)return 0;
  // Even column boundaries allow 32-bit DMA bursts.
  if((x0+l)&1)l=hi(0,l-1);
  if((x0+right)&1)right=lo(n,right+1);
 }
 const int w=right-l;
 *r=(EHRect){x0+l,y0+u,w,h-u};
 for(int y=u;y<h;y++){
  uint16_t *target=out+(y-u)*w;
  const uint16_t *source=out+y*n+l;
  // Move toward the start of the strip, so the two ranges may overlap.
  if(target!=source)for(int x=0;x<w;x++)target[x]=source[x];
  if(shadow){
   uint16_t *saved=shadow+(y0+y)*EH_W+x0+l;
   for(int x=0;x<w;x++)saved[x]=target[x];
  }
 }
 return 1;
}
