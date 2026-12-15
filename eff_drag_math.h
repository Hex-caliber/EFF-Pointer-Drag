#pragma once
#include <array>
#include <algorithm>
#include <cmath>
namespace EffDragMath {
struct DragScale {float scale,cap,rate;};
inline DragScale scaleForRig(bool chen,float amount,float cap,float rate){
  const float k=chen?std::clamp(amount,1.f,1.5f):1.f;
  return {k,std::min(cap*k,.06f),rate/k};
}
using V = std::array<float,3>;
inline V add(V a,V b){return {a[0]+b[0],a[1]+b[1],a[2]+b[2]};}
inline V sub(V a,V b){return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};}
inline V mul(V a,float s){return {a[0]*s,a[1]*s,a[2]*s};}
inline float dot(V a,V b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
inline V cross(V a,V b){
  return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};
}
inline float length(V a){return std::sqrt(dot(a,a));}
inline V limit(V a,float cap){
  const float size=length(a);
  if(!std::isfinite(size))return {};
  return size>cap?mul(a,cap/size):a;
}
inline bool triangle(V o,V d,V a,V b,V c,float& closest){
  const V ab=sub(b,a),ac=sub(c,a),p=cross(d,ac);
  const float det=dot(ab,p);
  if(std::abs(det)<1e-10f)return false;
  const V ao=sub(o,a),q=cross(ao,ab);
  const float u=dot(ao,p)/det,v=dot(d,q)/det,t=dot(ac,q)/det;
  if(!(u>=0&&v>=0&&u+v<=1&&t>.001f&&t<closest))return false;
  closest=t;
  return true;
}

// Ray direction is normalized by CursorRay.
inline bool sphere(V o,V d,V center,float radius,float& closest){
  V delta=sub(center,o);
  float depth=dot(delta,d);
  V side=sub(delta,mul(d,depth));
  float disc=radius*radius-dot(side,side);
  if(!(depth>0 && disc>=0))return false;
  float t=depth-std::sqrt(disc);
  if(!(t>.001f && t<closest))return false;
  closest=t;
  return true;
}
inline bool plane(V o,V d,V anchor,V normal,V& out){
  float denom=dot(normal,d);
  if(std::abs(denom)<.001f)return false;
  float t=dot(sub(anchor,o),normal)/denom;
  if(!(t>0&&t<1000))return false;
  out=add(o,mul(d,t));
  return true;
}
inline void spring(V& offset,V& velocity,V goal,float dt,float rate){
  float decay=std::exp(-rate*dt);
  V delta=sub(offset,goal),term=add(velocity,mul(delta,rate));
  offset=add(goal,mul(add(delta,mul(term,dt)),decay));
  velocity=mul(sub(velocity,mul(term,rate*dt)),decay);
}

// Exact solution of x" + 2*z*w*velocity + w*w*x = 0 for a stationary target.
inline void release(V& x,V& v,float dt,float w,float z){
  if(z>=.9999f){spring(x,v,{},dt,w);return;}
  float a=z*w,b=w*std::sqrt(1-z*z);
  float e=std::exp(-a*dt),c=e*std::cos(b*dt),s=e*std::sin(b*dt)/b;
  V old=x;
  x=add(mul(x,c+a*s),mul(v,s));
  v=sub(mul(v,c-a*s),mul(old,w*w*s));
}
}
