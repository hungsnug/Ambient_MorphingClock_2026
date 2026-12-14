#include "MorphEngine.h"
#include "Digit.h"
#include <cstdio>
#include <vector>
#include <string>
using namespace morph;
std::vector<std::string> g_frames; PxMATRIX* g_d;
static std::string fbStr(PxMATRIX& d){ std::string s; for(auto&r:d.fb) for(auto p:r) s+= p?'#':'.'; return s; }
void snap(){ g_frames.push_back(fbStr(*g_d)); }
static std::string cellStr(const Bitmap& b,int xo,int yo){ PxMATRIX d; for(int y=0;y<CELL_H;y++) for(int x=CELL_X0;x<CELL_X0+CELL_W;x++) if(b.get(x,y)) d.drawPixel(xo+x,31-(y+yo),1); return fbStr(d); }
int main(){
  initTables();
  int fails=0, cleanN=0;
  // 1. classic parity vs fixed Digit.cpp
  for(int a=0;a<10;a++) for(int b=0;b<10;b++){ if(a==b||!classicIsClean(a,b)) continue; cleanN++;
    PxMATRIX d; g_d=&d; g_frames.clear(); Digit dg(&d,0,53,8,1); dg.Draw(a); dg.Morph(b);
    Cell c; c.snap(a); c.setTarget(b,STYLE_CLASSIC,10); std::vector<std::string> mine;
    while(c.animating()){ c.step(); mine.push_back(cellStr(c.bitmap(),53,8)); }
    if(mine!=g_frames){ fails++; printf("classic mismatch %d>%d (%zu vs %zu frames)\n",a,b,mine.size(),g_frames.size()); } }
  printf("classic clean transitions: %d, parity failures: %d\n",cleanN,fails);
  const char* used[]={"0>1","1>2","2>3","3>4","4>5","5>6","6>7","7>8","8>9","9>0","5>0","2>0","3>0","2>1","1>0"};
  int usedClean=0; for(auto u:used){ if(classicIsClean(u[0]-'0',u[2]-'0')) usedClean++; else printf("clock transition %s NOT clean\n",u);} printf("clock transitions using classic: %d/15\n",usedClean);
  // 2. flow: every transition incl. blank ends on target, right frame count
  int flowFail=0, total=0, maxPairs=0;
  for(int a=0;a<11;a++) for(int b=0;b<11;b++){ if(a==b) continue; total++;
    for(int frames: {2,6,10,16}){
      Cell c; c.snap(a); c.setTarget(b,STYLE_FLOW,frames); int n=0; while(c.animating()){c.step();n++;}
      Bitmap want; drawDigit(want,b); if(!c.bitmap().equals(want)||n!=frames){flowFail++; printf("flow fail %d>%d f=%d n=%d\n",a,b,frames,n);} } }
  printf("flow transitions: %d x 4 frame counts, failures: %d\n",total,flowFail);
  // 3. retarget mid-animation snaps to previous target first
  Cell c; c.snap(3); c.setTarget(4,STYLE_FLOW,10); c.step(); c.step(); c.setTarget(5,STYLE_FLOW,10); while(c.animating()) c.step();
  Bitmap w; drawDigit(w,5); printf("retarget mid-morph ends clean: %s\n", c.bitmap().equals(w)?"yes":"NO");
  // 4. show a flow morph 3>8? print frames of 1>7 small
  Cell s; s.snap(7); s.setTarget(4,STYLE_FLOW,6); int k=0; while(s.animating()){ s.step(); k++; if(k==3){ for(int y=CELL_H-1;y>=0;y--){ for(int x=CELL_X0;x<CELL_X0+CELL_W;x++) putchar(s.bitmap().get(x,y)?'#':'.'); putchar('\n'); } } }
  return fails||flowFail;
}
