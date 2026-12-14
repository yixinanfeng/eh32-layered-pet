#include "director.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
enum {N=EH_W*EH_H};
static uint16_t history[N],screen[N],ref[N],strip[EH_W*EH_STRIP],edge[N];
static unsigned windows;
static int check(uint16_t *buffer){
    assert(!eh_rows(ref,0,EH_H));
    eh_refresh_begin(buffer);
    int pixels=0;
    for(int b=0;b<EH_BANDS;b++){
        EHRect r;
        int rc=eh_patch(strip,b,&r);
        assert(rc>=0);
        if(!rc)continue;
        assert(r.w>0 && !(r.w&1) && r.x>=0 && r.x+r.w<=EH_W);
        assert(r.h>0 && r.y>=b*EH_STRIP && r.y+r.h<=(b+1)*EH_STRIP);
        for(int y=0;y<r.h;y++)
            memcpy(screen+(y+r.y)*EH_W+r.x,strip+y*r.w,r.w*sizeof(*strip));
        pixels+=r.w*r.h; windows++;
    }
    assert(memcmp(screen,ref,sizeof(ref))==0);
    if(buffer)assert(memcmp(buffer,ref,sizeof(ref))==0);
    return pixels;
}
int main(int argc,char **argv){
    void *cache=malloc(eh_cache());
    assert(!eh_init(cache,eh_cache()));
    FILE *file=argc>1?fopen(argv[1],"wb"):NULL;
    assert(argc==1||file);
    const char *titles[]={"neutral","think","laugh","sequence","mouth only","still","mouth stress"};
    for(int j=0;j<7;j++){
        eh_refresh_reset();
        int total=0;windows=0;
        eh_hold_pose((j==4||j==6)?480:-1);
        for(unsigned frame=0;frame<EH_FRAMES;frame++){
            unsigned ms=frame*40;
            if(j==3)assert(!eh_show(ms,EH_ALL,EH_SCRIPTED));
            else assert(!eh_compose(j==1?EH_THINK:j==2?EH_LAUGH:EH_NEUTRAL,
                      j==5?480:ms,EH_ALL,j==6?(int)(frame*47%256):EH_SCRIPTED));
            int sent=check(history);
            if(!frame)assert(sent==N);
            else if(j==5)assert(!sent);
            if(j==3){
                if(!frame)memcpy(edge,ref,sizeof(edge));
                if(file)assert(fwrite(screen,2,N,file)==N);
            }
            total+=sent;
        }
        printf("%-18s %d pixels, %u windows, %.2f%% saved\n",
              titles[j],total,windows,100.-100.*total/(N*EH_FRAMES));
    }
    if(file)assert(!fclose(file));
    eh_hold_pose(-1);
    assert(!eh_show(EH_MS,EH_ALL,EH_SCRIPTED));check(history);
    assert(!memcmp(edge,ref,sizeof(edge)));
    EHRect r;
    eh_refresh_begin(history);
    assert(eh_patch(strip,0,&r)==0);
    assert(eh_patch(strip,0,&r)<0);
    assert(check(history)==N);
    assert(check(NULL)==N && check(NULL)==N && check(history)==N);
    const unsigned stages[]={EH_LOOK,EH_YAWN,EH_DOZE,EH_ASLEEP,EH_ASLEEP};
    for(unsigned f=0;f<5*EH_FRAMES;f++){
        unsigned ms=f*40;
        assert(eh_idle_clip(ms)==stages[f/EH_FRAMES]);
        assert(!eh_idle(ms,EH_ALL));
        check(history);
        if(f==3*EH_FRAMES)memcpy(edge,ref,sizeof edge);
        if(f==4*EH_FRAMES)assert(!memcmp(edge,ref,sizeof edge));
    }
    puts("Idle sequence and sleep loop: 600 frames OK");
    unsigned k=0;
    for(int a=0;a<eh_count();a++)for(int b=0;b<eh_count();b++)if(a!=b){
        for(int mode=0;mode<3;mode++)for(int t=0;t<=EH_BLEND_MS;t+=40,k++){
            int voice=mode==0?EH_SILENT:mode==1?EH_SCRIPTED:(int)(k*31%256);
            unsigned mask=mode!=2?EH_ALL:(k*17)%64;
            eh_follow(k%13!=0);
            assert(!eh_transition(a,b,k*40,mask,voice,t));
            check(history);
            if(t==0||t==EH_BLEND_MS){
                assert(!eh_compose(t?b:a,k*40,mask,voice));
                assert(!eh_rows(edge,0,EH_H));
                assert(!memcmp(edge,ref,sizeof(ref)));
            }
        }
    }
    printf("%d directed transitions, %u frames verified against full raster, endpoints and fallback OK\n",eh_count()*(eh_count()-1),k);
    free(cache);
    return 0;
}
