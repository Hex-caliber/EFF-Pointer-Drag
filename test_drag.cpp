#include "eff_drag_math.h"
#include <cassert>
#include <cstdio>
using namespace EffDragMath;
int main(){
  auto normal=scaleForRig(false,1.5f,.04f,40.f);
  assert(normal.scale==1 && normal.cap==.04f && normal.rate==40.f);
  auto chen=scaleForRig(true,1.25f,.04f,40.f);
  assert(std::abs(chen.cap-.05f)<1e-6f && chen.rate==32.f);
  assert(scaleForRig(true,1.7f,.04f,40.f).cap<=.06f);
  assert(scaleForRig(true,1.f,.04f,40.f).rate==40.f);
  puts("PASS Chen scale, limits, restore and non-Chen isolation");
  V o{},d{0,0,1},hit{};
  float nearest=1000;
  assert(sphere(o,d,{.10f,0,3},.115f,nearest));
  assert(!sphere(o,d,{.12f,0,2},.115f,nearest));
  assert(!sphere(o,d,{0,0,-2},.115f,nearest));
  assert(sphere(o,d,{0,0,2},.115f,nearest)&&std::abs(nearest-1.885f)<.0001f);
  assert(!sphere(o,d,{0,0,3},.115f,nearest));
  float t=1000;
  assert(triangle(o,d,{-1,-1,4},{1,-1,4},{0,1,4},t)&&t==4);
  assert(triangle(o,d,{-1,-1,2},{1,-1,2},{0,1,2},t)&&t==2);
  assert(!triangle(o,d,{-1,-1,3},{1,-1,3},{0,1,3},t)&&t==2);
  assert(!triangle(o,d,{2,-1,1},{3,-1,1},{2,1,1},t));
  assert(!triangle(o,d,{0,0,0},{0,0,0},{0,0,0},t));
  assert(!triangle(o,d,{-1,-1,-2},{1,-1,-2},{0,1,-2},t));
  assert(plane(o,{.01f,.02f,1},{0,0,2},d,hit));
  assert(std::abs(hit[0]-.02f)<1e-6f&&std::abs(hit[1]-.04f)<1e-6f);
  assert(!plane(o,{1,0,0},{0,0,2},d,hit));
  assert(std::abs(length(limit({3,4,0},.038f))-.038f)<1e-6f);
  for(int rate:{30,60,144}){
    V x{},v{},goal{.03f,.01f,0};
    for(int i=0;i<rate;++i)spring(x,v,goal,1.f/rate,45);
    assert(length(sub(x,goal))<1e-5f);
    for(int i=0;i<rate;++i)spring(x,v,{},1.f/rate,18);
    assert(length(x)<1e-6f);
  }
  for(float z:{.25f,.56f,1.f})for(int rate:{30,60,144}){
    V x{.038f,0,0},v{};
    float low=0;
    for(int j=0;j<rate*5;j++){
      EffDragMath::release(x,v,1.f/rate,20,z);
      low=std::min(low,x[0]);
      assert(std::isfinite(x[0])&&length(x)<=.03801f);
      if(j+1==rate/2){V a{.038f,0,0},b{};EffDragMath::release(a,b,.5f,20,z);assert(length(sub(a,x))<1e-6f);}
    }
    assert(length(x)<1e-6f);
    assert(z==1?low>=0:low<-.001f);
  }
  puts("PASS rebound, damping, convergence, frame independence");
  puts("PASS hit, nearest surface, miss, behind, plane, cap, release at 30/60/144 Hz");
}
