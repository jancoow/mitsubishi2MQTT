#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cassert>
#include <cmath>
#include "../src/mitsubishi2mqtt/cn105_extra.h"
static unsigned parse(const char* s, uint8_t* b){unsigned n=0;char*e;while(*s){long v=strtol(s,&e,16);if(e==s)break;b[n++]=v;s=e;}return n;}
static void fix(uint8_t*b){uint8_t s=0;for(int i=0;i<21;i++)s+=b[i];b[21]=0xfc-s;}
int main(){
  uint8_t b[37]={0}; Cn105Extra x;
  // real packet from the living room unit, 8 Dec 15:12
  unsigned n=parse("fc 62 01 30 10 06 00 00 00 01 07 af d5 12 00 00 42 00 00 00 00 77",b);
  assert(cn105ParseExtra(b,n,x)==0x06); assert(x.powerW==1967); assert(fabs(x.energyKwh-5454.6)<1e-9);
  // corrupted checksum -> ignored
  b[21]^=1; Cn105Extra y; assert(cn105ParseExtra(b,n,y)==0 && !y.hasPower);
  // 0x03: outdoor 6.5C (0x8d), runtime 821234 min (0x0c87f2)
  n=parse("fc 62 01 30 10 03 00 00 0b 00 8d a2 a6 00 00 00 0c 87 f2 00 00 00",b); fix(b);
  Cn105Extra z; assert(cn105ParseExtra(b,n,z)==0x03); assert(z.hasOutdoor && z.outdoorC==6.5f); assert(z.runtimeMin==821234);
  // outdoor 0 = not available; negative temp 0x7a = -3C
  b[10]=0; fix(b); Cn105Extra w; cn105ParseExtra(b,n,w); assert(!w.hasOutdoor);
  b[10]=0x7a; fix(b); cn105ParseExtra(b,n,w); assert(w.outdoorC==-3.0f);
  // request packets (0x42) and short packets ignored
  b[1]=0x42; fix(b); assert(cn105ParseExtra(b,n,w)==0); assert(cn105ParseExtra(b,10,w)==0);
  // operating flag from the real 0x06 packet (d4 = 01)
  n=parse("fc 62 01 30 10 06 00 00 00 01 07 af d5 12 00 00 42 00 00 00 00 77",b);
  Cn105Extra o; cn105ParseExtra(b,n,o); assert(o.hasOperating && o.operating);
  // 0x03 second temperature d7 = 0xa6 -> 19C
  n=parse("fc 62 01 30 10 03 00 00 0b 00 8d a2 a6 00 00 00 0c 87 f2 00 00 00",b); fix(b);
  Cn105Extra t; cn105ParseExtra(b,n,t); assert(t.hasTemp2 && t.temp2C==19.0f);
  // 0x09: preheat, stage moderate, auto sub mode inactive
  n=parse("fc 62 01 30 10 09 00 00 04 04 40 00 00 00 00 00 00 00 00 00 00 00",b); fix(b);
  Cn105Extra m; assert(cn105ParseExtra(b,n,m)==0x09); assert(m.hasSubMode && m.subMode==4 && m.stage==4 && m.autoSubMode==0x40);
  assert(strcmp(cn105SubModeName(m.subMode),"preheat")==0 && strcmp(cn105StageName(m.stage),"moderate")==0);
  assert(strcmp(cn105AutoSubModeName(m.autoSubMode),"auto_inactive")==0);
  assert(cn105SubModeName(0x20)==nullptr && cn105StageName(7)==nullptr);
  puts("all tests passed");
}
