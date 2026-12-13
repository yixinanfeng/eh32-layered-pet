#include "speech.h"
#include <stdio.h>
#include <assert.h>
enum { LENGTH=640 };
static int16_t samples[LENGTH];
static void fill(int low,int high){
    for(int i=0;i<LENGTH;i++)samples[i]=i&1?low:high;
}
int main(void){
    EHVoice mic={0};
    fill(1200,1200);
    assert(!eh_pcm16(&mic,samples,LENGTH));
    fill(-96,96);
    assert(!eh_pcm16(&mic,samples,LENGTH));
    fill(-1400,1400);
    int small=eh_pcm16(&mic,samples,LENGTH);
    assert(small>16 && small<128);
    fill(-32768,32767);
    int loud=eh_pcm16(&mic,samples,LENGTH);
    assert(loud>200);
    for(int i=0;i<5;i++)loud=eh_pcm16(&mic,samples,LENGTH);
    assert(loud==255);
    fill(0,0);
    for(int i=0;i<10;i++){
        int quiet=eh_pcm16(&mic,samples,LENGTH);
        assert(quiet<=loud);loud=quiet;
    }
    assert(!loud);
    fill(-3000,3000);
    assert(eh_pcm16(&mic,samples,LENGTH)>80);
    assert(!eh_pcm16(&mic,NULL,0) && mic.envelope==0);
    puts("PCM16: DC, noise gate, quiet/loud, full scale, decay and seek reset OK");
}
