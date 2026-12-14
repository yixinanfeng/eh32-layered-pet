#include "eh.h"
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
static uint16_t base[57600],full[57600],row[240*60],zero[57600];
static void run(unsigned mood,unsigned ms,int speech,uint16_t *dst){
 assert(!eh_compose(mood,ms,EH_ALL,speech));
 assert(!eh_rows(dst,0,240));
}
int main(int argc,char **argv){
 void *mem=malloc(eh_cache());assert(mem);assert(!eh_init(mem,eh_cache()));
 assert(eh_compose(0,0,EH_ALL,-3));assert(eh_compose(0,0,EH_ALL,256));
 const char *names[]={"smiling","happy","love","sleepy","surprised","thinking","crying","angry","winking","neutral","shy","starry","pout","giggle","moved","speechless","disdain","afraid","hungry","listen","look","yawn","doze","asleep","read","question","found"};
 assert((size_t)eh_count()==sizeof names/sizeof names[0]);
 for(int m=0;m<eh_count();m++){
  FILE *f=NULL;
  if(argc==2){
   char name[512];snprintf(name,sizeof name,"%s/%s.raw",argv[1],names[m]);f=fopen(name,"wb");assert(f);
  }
  int changed=0;
  for(int i=0;i<=EH_FRAMES;i++){
   unsigned t=i*40;
   run(m,t,EH_SILENT,base);
   run(m,t,EH_SCRIPTED,full);
   if(!i)memcpy(zero,full,sizeof full);
   if(i==EH_FRAMES)assert(!memcmp(zero,full,sizeof full));
   if(m==EH_NEUTRAL){
    assert(!eh_prepare(EH_TALK,t,EH_ALL));assert(!eh_rows(row,150,60));
    assert(!memcmp(full+150*240,row,sizeof row));
   }
   int diff=0;
   for(int j=0;j<57600;j++)if(full[j]!=base[j]){
    assert(j%240>=91&&j%240<147&&j/240>=152&&j/240<213);diff++;
   }
   if(diff)changed++;
   if(f&&i<120)assert(fwrite(m==EH_NEUTRAL?base:full,sizeof full,1,f)==1);
   // Keep all non-mouth layers identical, including with the base layer hidden.
   assert(!eh_compose(m,t,EH_ALL^EH_MOUTH,EH_SILENT));assert(!eh_rows(row,150,60));
   assert(!eh_compose(m,t,EH_ALL^EH_MOUTH,EH_SCRIPTED));assert(!eh_rows(full,150,60));
   assert(!memcmp(row,full,sizeof row));
   assert(!eh_compose(m,t,EH_MOUTH,0));assert(!eh_rows(row,150,60));
   assert(!eh_compose(m,t,EH_MOUTH,255));assert(!eh_rows(full,150,60));
   assert(memcmp(row,full,sizeof row));
  }
  assert(changed>72);
  if(f)fclose(f);
 }
 puts("All moods: single-mouth isolation, loop, volume extremes & neutral compatibility OK");
 free(mem);return 0;
}
