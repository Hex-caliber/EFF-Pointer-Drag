#include <cassert>
#include <cstdio>
int l=0,r=1,removed=2; int calls=0;bool fail=false;
namespace RuntimeShapes{ bool Alive(void* p){return p==&l||p==&r;} }
namespace FullResourceReload{struct {void* isChild=&r;}api;}
template<class T>T Scalar(void*,void* self,void** args){
 ++calls;if(fail)throw 1;return self==&l&&args[0]==&r;
}
bool Descendant(void* target,void* ancestor) {
  // A stage switch may retire a Transform during display/cloth rebinding.
  // Avoid the unchecked GetParent icall: a managed exception there can
  // escape the native frame. Use the existing managed IsChildOf binding.
  if(!target || !ancestor || target==ancestor || !FullResourceReload::api.isChild)return false;
  try {
    if(!RuntimeShapes::Alive(target) || !RuntimeShapes::Alive(ancestor))return false;
    void* args[]={ancestor};
    return Scalar<unsigned char>(FullResourceReload::api.isChild,target,args)!=0;
  } catch (...) {
    return false;
  }
}
int main(){
 assert(!Descendant(nullptr,&l)&&!Descendant(&l,nullptr)&&!Descendant(&l,&l));
 assert(!Descendant(&removed,&l)&&!Descendant(&r,&removed)&&calls==0);
 assert(Descendant(&l,&r)&&!Descendant(&r,&l)&&calls==2);
 fail=true;assert(!Descendant(&l,&r)&&calls==3);
 FullResourceReload::api.isChild=nullptr;
 assert(!Descendant(&l,&r)&&calls==3);
 puts("PASS missing, stale, self, valid, exception, unavailable cloth transforms");
}
