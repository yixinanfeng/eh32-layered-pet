#include "eh.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <time.h>
static uint16_t a[57600],b[57600];
int main(int argc,char **argv){
 void *p=malloc(eh_cache());assert(p);
 assert(eh_init(p,eh_cache()-1)!=0);
 assert(eh_init(p,eh_cache())==0);
 printf("assets=%zu cache=%zu clips=%d\n",eh_bytes(),eh_cache(),eh_count());
 assert(eh_prepare(eh_count(),0,EH_ALL)!=0);
 clock_t start=clock();
 for(int m=0;m<eh_count();m++){
  char fn[512];FILE *f=NULL;
  if(argc==2){snprintf(fn,sizeof fn,"%s/%02d.raw",argv[1],m+1);f=fopen(fn,"wb");assert(f);}
  int diff=0;
  for(int i=0;i<=120;i++){
   assert(eh_prepare(m,i*40,EH_ALL)==0);
   for(int y=0;y<240;y+=12)assert(!eh_rows(b+240*y,y,12));
   if(!i)memcpy(a,b,sizeof a);
   if(i==120)assert(!memcmp(a,b,sizeof a));
   else{
    if(memcmp(a,b,sizeof a))diff++;
    if(f)assert(fwrite(b,sizeof b,1,f)==1);
   }
   if(i==42){assert(!eh_rows(a,0,240));assert(!memcmp(a,b,sizeof a));eh_prepare(m,0,EH_ALL);eh_rows(a,0,240);}
  }
  assert(diff>100);
  assert(!eh_prepare(m,0,EH_BACK));assert(!eh_rows(a,0,240));
  assert(!eh_prepare(m,720,EH_BACK));assert(!eh_rows(b,0,240));assert(memcmp(a,b,sizeof a));
  if(f)fclose(f);
  assert(eh_rows(a,239,2)!=0);
  for(int mask=0;mask<=EH_ALL;mask++){assert(!eh_prepare(m,720,mask));assert(!eh_rows(a,0,240));}
 }
 // Live audio level must affect the mouth and no other layer.
 assert(!eh_prepare_talk(1480,EH_ALL,0));assert(!eh_rows(a,0,240));
 assert(!eh_prepare_talk(1480,EH_ALL,255));assert(!eh_rows(b,0,240));
 int touched=0;
 for(int i=0;i<57600;i++)if(a[i]!=b[i]){
  assert(i%240>=99&&i%240<139&&i/240>=170&&i/240<204);touched++;
 }
 assert(touched>50);
 for(int level=0;level<256;level++){
  assert(!eh_prepare_talk(40*level,EH_ALL^EH_MOUTH,level));assert(!eh_rows(a,170,36));
  assert(!eh_prepare(EH_TALK,40*level,EH_ALL^EH_MOUTH));assert(!eh_rows(b,170,36));
  assert(!memcmp(a,b,36*240*sizeof(uint16_t)));
 }
 printf("loops, strip equivalence, masks and bounds passed. Host CPU %.2fs\n",(double)(clock()-start)/CLOCKS_PER_SEC);
 free(p);
}
