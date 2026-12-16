#pragma once
#include "eff_drag_math.h"

namespace Entry::RuntimePointerDrag {
using namespace EffDragMath;
using RuntimeShapes::Ref;
using RuntimeShapes::Alive;
using RuntimeShapes::Call;
using RuntimeShapes::Scalar;
using RuntimeGlobalBonePoses::Binding;
using RuntimeGlobalBonePoses::Mat4;
namespace Gizmo = RuntimeStageGizmo;

// Keep Unity work on the frame thread. Only the two pointer buttons are
// sampled on the existing EFF input loop, and only while the game has focus.
std::atomic<bool> buttonHeld{false}, pressPending{false};
void SampleButtons(bool focused) noexcept {
  bool down=focused && ((GetAsyncKeyState(VK_LBUTTON)&0x8000) ||
                        (GetAsyncKeyState(VK_XBUTTON1)&0x8000));
  bool wasDown=buttonHeld.exchange(down);
  if(!focused||GetForegroundWindow()!=RuntimeControls::panel.gameWindow.load()){
    pressPending=false;
  }else if(down&&!wasDown){
    pressPending=true;
  }
}

struct Methods {
  void *held=nullptr,*pressed=nullptr,*cursor=nullptr;
  void *allCameras=nullptr,*screenToWorld=nullptr;
  void *meshClass=nullptr, *ctor=nullptr, *bake=nullptr, *triangles=nullptr;
  void *world=nullptr, *inverse=nullptr, *vertices=nullptr, *destroy=nullptr;
  bool ready=false;
} methods;

void Bind(void** assemblies,size_t count) noexcept {
  try {
    if(auto input=FindClass("UnityEngine","Input",assemblies,count)){
      methods.held=Exact(input,"GetMouseButton",{"System.Int32"},"System.Boolean",true);
      methods.pressed=Exact(input,"GetMouseButtonDown",{"System.Int32"},"System.Boolean",true);
      methods.cursor=Exact(input,"get_mousePosition",{},"UnityEngine.Vector3",true);
    }
    Log("[POINTER-DRAG-v6.1.4] Unity held=%d pressed=%d cursor=%d",!!methods.held,!!methods.pressed,!!methods.cursor);
    auto mesh=FindClass("UnityEngine","Mesh",assemblies,count);
    auto skin=FindClass("UnityEngine","SkinnedMeshRenderer",assemblies,count);
    auto tr=FindClass("UnityEngine","Transform",assemblies,count);
    auto obj=FindClass("UnityEngine","Object",assemblies,count);
    if(auto cam=FindClass("UnityEngine","Camera",assemblies,count)){
      methods.allCameras=Exact(cam,"get_allCameras",{},"UnityEngine.Camera[]",true);
      methods.screenToWorld=Exact(cam,"ScreenToWorldPoint",{"UnityEngine.Vector3"},"UnityEngine.Vector3",false);
    }
    if(!mesh||!skin||!tr||!obj)return;
    methods.meshClass=mesh;
    methods.ctor=Exact(mesh,".ctor",{},"System.Void",false);
    methods.bake=Exact(skin,"BakeMesh",{"UnityEngine.Mesh"},"System.Void",false);
    methods.triangles=Exact(mesh,"get_triangles",{},"System.Int32[]",false);
    methods.vertices=Exact(mesh,"get_vertices",{},"UnityEngine.Vector3[]",false);
    methods.destroy=Exact(obj,"Destroy",{"UnityEngine.Object"},"System.Void",true);
    methods.world=Exact(tr,"get_localToWorldMatrix",{},"UnityEngine.Matrix4x4",false);
    methods.inverse=Exact(tr,"get_worldToLocalMatrix",{},"UnityEngine.Matrix4x4",false);
    methods.ready=methods.ctor&&methods.bake&&methods.triangles&&methods.vertices&&
      methods.world&&methods.inverse&&methods.destroy&&il2cpp_object_new;
    Log("[POINTER-DRAG-v6.1.4] mesh=%d ray=%d unproject=%d cameras=%d",int(methods.ready),int(Gizmo::rayReady),int(methods.screenToWorld!=nullptr),int(methods.allCameras!=nullptr));
  } catch(...) { Log("[POINTER-DRAG] Unity picking API unavailable"); }
}

V transform(const Mat4& m,V v,float w){
  V out{};
  for(int i=0;i<3;++i)out[i]=m.At(i,0)*v[0]+m.At(i,1)*v[1]+m.At(i,2)*v[2]+m.At(i,3)*w;
  return out;
}

struct TemporaryMesh {
  Ref ref;
  ~TemporaryMesh(){
    try { if(Alive(ref.Get())){void* args[]={ref.Get()};Call(methods.destroy,nullptr,args);} } catch(...) {}
  }
};

template<class T> bool ReadArray(void* object,void* method,size_t maximum,std::vector<T>& out){
  auto data=Ref::Make(Call(method,object),false);
  size_t n=0;
  if(!data.Get()||!ArrayLength(data.Get(),&n)||!n||n>maximum)return false;
  out.resize(n);
  return CopyRaw(reinterpret_cast<char*>(data.Get())+32,out.data(),n*sizeof(T));
}

// The hit test runs only on the down edge. No mesh is copied during a drag.
bool HitSurface(void* root,V origin,V dir,float& closest){
  if(!FullResourceReload::api.components||!RuntimeGameBones::api.skinType.Get()||
     !RuntimeGameBones::api.componentTransform||!RuntimeShapes::api.getEnabled)return false;
  unsigned char inactive=0;
  void* args[]={RuntimeGameBones::api.skinType.Get(),&inactive};
  auto skins=Ref::Make(Call(FullResourceReload::api.components,root,args),false);
  TemporaryMesh scratch{Ref::Make(il2cpp_object_new(methods.meshClass),false)};
  if(!scratch.ref.Get())return false;
  Call(methods.ctor,scratch.ref.Get());
  bool hit=false;
  std::vector<V> verts;
  std::vector<unsigned> indices;
  for(auto skin:FullResourceReload::ReferenceArray(skins.Get())){
    if(!Alive(skin)||!RuntimeShapes::ActualEnabled(skin))continue;
    if((RuntimeShapes::api.rendererVisible||RuntimeShapes::api.rendererVisibleIcall)&&
       !RuntimeShapes::RendererRendered(skin))continue;
    auto tr=Call(RuntimeGameBones::api.componentTransform,skin);
    if(!Alive(tr)||!Alive(RuntimeShapes::SourceMesh(skin)))continue;
    void* bakeArgs[]={scratch.ref.Get()};
    Call(methods.bake,skin,bakeArgs);
    if(!ReadArray(scratch.ref.Get(),methods.vertices,1000000,verts)||
       !ReadArray(scratch.ref.Get(),methods.triangles,6000000,indices))continue;
    auto inv=Scalar<Mat4>(methods.inverse,tr);
    V o=transform(inv,origin,1),d=transform(inv,dir,0);
    for(size_t i=0;i+2<indices.size();i+=3){
      unsigned a=indices[i],b=indices[i+1],c=indices[i+2];
      if(a>=verts.size()||b>=verts.size()||c>=verts.size())continue;
      if(triangle(o,d,verts[a],verts[b],verts[c],closest))hit=true;
    }
  }
  return hit;
}

struct Grab {
  Ref root, target, parent, camera;
  V anchor{}, normal{}, offset{}, velocity{}, baseline{}, written{};
  std::string package;
  ULONGLONG previewStart=0;
  bool applied=false, held=false, reported=false;
} grab;

void Undo(){
  if(!grab.applied)return;
  auto tr=grab.target.Get();
  if(Alive(tr)&&length(sub(RuntimeBones::ReadLocalPos(tr),grab.written))<.00001f)
    RuntimeBones::WriteLocalPosition(tr,grab.baseline.data());
  grab.applied=false;
}
void Reset(){Undo();grab=Grab{};}

bool Matches(const Binding& b){
  return b.targetLeafLower!="bip001_spine2"&&b.rule&&(b.rule->id=="RulePointerDragTargets"||b.rule->id=="RulePointerArdelia")&&
    (b.package=="EFF_Pointer_Drag"||b.package.rfind("EFF_Pointer_Drag_INSTANCE_",0)==0);
}
double Setting(const std::string& pkg,const char* key,double fallback){
  const auto& values=RuntimeControls::EffectiveValues(pkg);
  auto it=values.find(key);
  return it==values.end()?fallback:it->second;
}

float Tune(const std::string& pkg,const char* key,float def,float lo,float hi){
  float v=float(Setting(pkg,key,def));
  return std::isfinite(v)?std::clamp(v,lo,hi):def;
}
bool Begin(void* cam,V origin,V dir,bool ui){
  float closest=1000;
  Binding* chosen=nullptr;
  unsigned approx=0;
  Binding* proxy=nullptr;
  float proxyDepth=1000, gap=1000;
  for(auto& row:RuntimeGlobalBonePoses::roots){
    auto& cache=row.second;
    auto root=cache.root.Get();
    if(!Alive(root)||!RuntimeShapes::ActiveInHierarchy(root))continue;
    if(ui && !FullResourceReload::liveUIModels.empty() &&
       !std::any_of(FullResourceReload::liveUIModels.begin(),FullResourceReload::liveUIModels.end(),
          [&](const auto& entry){return entry.second.root.Get()==root;}))continue;
    std::vector<std::pair<Binding*,V>> candidates;
    for(auto& b:cache.bindings){
      if(!Matches(b)||!Alive(b.target.Get())||!Alive(b.source.Get())||
         RuntimeBones::bones.count(b.target.Get())||!Setting(b.package,"$drag_enabled",0))continue;
      V center=RuntimeBones::ReadWorldPos(b.target.Get(),RuntimeGlobalBonePoses::api.getPos);
      V rel=sub(center,origin);
      float depth=dot(rel,dir);
      if(depth>0&&depth<closest+.25f&&length(sub(rel,mul(dir,depth)))<.21f)
        candidates.emplace_back(&b,center);
    }
    if(candidates.empty())continue;
    ++approx;
    for(auto& c:candidates){
      V rel=sub(c.second,origin);
      gap=std::min(gap,length(sub(rel,mul(dir,dot(rel,dir)))));
      float r=Tune(c.first->package,"$drag_radius",.115f,.05f,.18f);
      if(sphere(origin,dir,c.second,r,proxyDepth))proxy=c.first;
    }
    if(!HitSurface(root,origin,dir,closest))continue;
    chosen=nullptr;
    float nearest=.185f;
    V hit=add(origin,mul(dir,closest));
    for(auto& candidate:candidates){
      float dist=length(sub(hit,candidate.second));
      if(dist<nearest){nearest=dist;chosen=candidate.first;}
    }
  }
  if(!chosen && proxy && (ui || closest>=1000)){
    chosen=proxy;
    closest=proxyDepth;
    Log("[POINTER-DRAG-v6.1.4] sphere gap=%.4f ui=%d",gap,ui);
  }
  if(!chosen){
    if(approx)Log("[POINTER-DRAG-v6.1.4] near=%u gap=%.4f surface=%.4f",approx,gap,closest);
    return false;
  }

  grab.root=chosen->root;
  grab.target=chosen->target;
  grab.parent=chosen->source;
  if(FullResourceReload::api.parent){
    auto actual=Call(FullResourceReload::api.parent,chosen->target.Get());
    if(Alive(actual))grab.parent=Ref::Make(actual,true);
  }
  grab.camera=Ref::Make(cam,true);
  grab.package=chosen->package;
  grab.normal=dir;
  grab.anchor=add(origin,mul(dir,closest));
  grab.held=true;
  Log("[POINTER-DRAG] hit bone=%s depth=%.3f",chosen->targetLeafLower.c_str(),closest);
  return true;
}

bool CursorRay(void* cam,V& origin,V& dir){
  float x=0,y=0;
  bool over=false;
  if(!Alive(cam))return false;
  if(!RuntimeCamera::dragView.request && methods.cursor && methods.held){
    try{
      auto pt=Scalar<V>(methods.cursor);
      if(std::isfinite(pt[0])&&std::isfinite(pt[1])&&pt[0]>=0&&pt[1]>=0&&(pt[0]>0||pt[1]>0)){
        x=pt[0];y=pt[1];over=true;
      }
    }catch(...){methods.cursor=nullptr;}
  }
  if(!over&&(!Gizmo::GetCursorInUnityScreen(cam,x,y,over)||!over))return false;
  if(methods.screenToWorld){
    try {
      V screen{x,y,.01f};
      void* args[]={screen.data()};
      origin=Scalar<V>(methods.screenToWorld,cam,args);
      screen[2]=1.01f;
      V axis=sub(Scalar<V>(methods.screenToWorld,cam,args),origin);
      float n=length(axis);
      if(std::isfinite(n)&&n>.0001f&&std::isfinite(length(origin))){
        dir=mul(axis,1.f/n);
        return true;
      }
    } catch(...) {}
  }
  return Gizmo::TryScreenPointToRay(cam,x,y,origin,dir);
}

bool Acquire(){
  bool ui=RuntimeStage::HasActiveUIModel();
  std::vector<void*> cameras;
  Ref list;
  if(methods.allCameras){
    try {
      list=Ref::Make(Call(methods.allCameras,nullptr),false);
      if(list.Get())cameras=FullResourceReload::ReferenceArray(list.Get());
    } catch(...) {}
  }
  auto main=Gizmo::api.getMainCamera?Call(Gizmo::api.getMainCamera,nullptr):nullptr;
  cameras.erase(std::remove(cameras.begin(),cameras.end(),main),cameras.end());
  if(Alive(main)){
    if(ui)cameras.push_back(main);
    else cameras.insert(cameras.begin(),main);
  }
  unsigned rays=0;
  for(auto cam:cameras){
    V origin{},dir{};
    if(!CursorRay(cam,origin,dir))continue;
    ++rays;
    if(Begin(cam,origin,dir,ui))return true;
    // A preview camera may be active before the UI registry is populated.
  }
  Log("[POINTER-DRAG-v6.1.4] miss ui=%d cameras=%zu rays=%u roots=%zu",int(ui),cameras.size(),rays,RuntimeGlobalBonePoses::roots.size());
  return false;
}

bool OverPanel(HWND panel){
  if(!panel||!IsWindowVisible(panel))return false;
  RECT r{}; POINT pt{};
  return !GetCursorPos(&pt)||!GetWindowRect(panel,&r)||PtInRect(&r,pt);
}

bool Preview(const std::string& pkg,const std::string& key,ULONGLONG now){
  if(!Setting(pkg,"$drag_enabled",0)||!Setting(pkg,"$drag_preview",1))return false;
  Binding* target=nullptr;
  for(auto& row:RuntimeGlobalBonePoses::roots){
    auto& cache=row.second;
    auto root=cache.root.Get();
    if(!Alive(root)||!RuntimeShapes::ActiveInHierarchy(root))continue;
    if(!std::any_of(FullResourceReload::liveUIModels.begin(),FullResourceReload::liveUIModels.end(),
       [&](const auto& item){return item.second.root.Get()==root;}))continue;
    if(key=="$drag_chen"&&cache.character!="chen")continue;
    for(auto& b:cache.bindings){
      if(b.package!=pkg||!Matches(b)||!Alive(b.target.Get())||!Alive(b.source.Get())||
         RuntimeBones::bones.count(b.target.Get()))continue;
      if(target&&target->root.Get()!=root)return false;
      target=&b;
      break;
    }
  }
  if(!target)return false;
  Reset();
  grab.target=target->target;grab.root=target->root;grab.parent=target->source;
  grab.package=pkg;grab.held=true;grab.previewStart=now;
  Log("[POINTER-DRAG-v6.1.4] preview key=%s",key.c_str());
  return true;
}
void UpdateWorldLock(HWND window,bool focused){
  if(focused && RuntimeCamera::DragKeys() && RuntimeCamera::WorldViewAllowed()){
    for(const auto& route:RuntimeControls::globalBonePoses){
      if(!route.owner||!route.rule||route.rule->id!="RulePointerDragTargets")continue;
      const auto& id=route.owner->id;
      if(id!="EFF_Pointer_Drag"&&id.rfind("EFF_Pointer_Drag_INSTANCE_",0)!=0)continue;
      if(!Setting(id,"$drag_enabled",0)||!Setting(id,"$world_camera_lock",1))continue;
      auto& view=RuntimeCamera::dragView;
      if(!view.request)view.scene=RuntimeStage::SceneTransitionRevision();
      view.request=GetTickCount64();
      Gizmo::GameInputInterceptor::Instance().SetDragCameraLock(window,true);
      return;
    }
  }
  if(RuntimeCamera::dragView.request)RuntimeCamera::EndDragView();
}
void Tick(int frame) noexcept {
  static int last=-1;
  static bool previous=false;
  static ULONGLONG then=0;
  if(frame==last)return;
  last=frame;
  try {
    const bool pending=pressPending.exchange(false);

    auto window=RuntimeControls::panel.gameWindow.load();
    bool focused=window&&GetForegroundWindow()==window;
    const bool previouslyLocked=RuntimeCamera::dragView.request!=0;
    UpdateWorldLock(window,focused);
    if(previouslyLocked&&!RuntimeCamera::dragView.request&&grab.held&&!grab.previewStart)Reset();
    bool unity=false,pressed=false;
    if(focused&&methods.held){
      int button=0;
      void* args[]={&button};
      try{
        unity=Scalar<unsigned char>(methods.held,nullptr,args)!=0;
        if(!unity&&methods.pressed)pressed=Scalar<unsigned char>(methods.pressed,nullptr,args)!=0;
      }catch(...){
        methods.held=nullptr;
        Log("[POINTER-DRAG-v6.1.4] Unity input unavailable, using window input");
      }
    }
    bool asyncHeld=focused&&((GetAsyncKeyState(VK_LBUTTON)&0x8000)||(GetAsyncKeyState(VK_XBUTTON1)&0x8000));
    bool queued=focused&&((GetKeyState(VK_LBUTTON)&0x8000)||(GetKeyState(VK_XBUTTON1)&0x8000));
    bool sampled=focused&&buttonHeld.load();
    bool down=unity||asyncHeld||queued||sampled;
    bool edge=!previous && (down||pending||pressed);
    if(edge)Log("[POINTER-DRAG-v6.1.4] press unity=%d pressed=%d async=%d queue=%d sampled=%d pending=%d",unity,pressed,asyncHeld,queued,sampled,pending);
    previous=down;
    auto now=GetTickCount64();
    float dt=std::clamp(float(now-then)*.001f,.001f,.05f);
    then=now;
    static ULONGLONG heartbeat=0;
    if(now>=heartbeat){
      Log("[POINTER-DRAG-v6.1.4] frame=%d roots=%zu routes=%zu bind=%d window=%d focus=%d panel=%d down=%d unityAPI=%d",frame,RuntimeGlobalBonePoses::roots.size(),RuntimeControls::globalBonePoses.size(),int(RuntimeControls::anyGlobalBonePoseRunsOutsideCustomAnim),!!window,focused,int(RuntimeControls::panel.open.load()),down,!!methods.held);
      heartbeat=now+30000;
    }
    auto panel=RuntimeControls::panel.window.load();
    const bool opened=RuntimeControls::panel.open.load();
    const bool panelFocus=opened&&panel&&GetForegroundWindow()==panel;
    const bool uiMouse=opened&&(panelFocus||OverPanel(panel));
    if(uiMouse){edge=false;down=false;}
    std::string request;
    request.swap(RuntimeControls::pointerPreviewPackage);
    if(!edge&&!grab.target.handle&&request.empty())return;
    if(!methods.ready||(!Gizmo::rayReady&&!methods.screenToWorld)||!window||
       (!focused&&!panelFocus)||RuntimeControls::panel.modsHidden||RuntimeControls::panel.stopping||
       RuntimeControls::ProtectNativeAnimation()||!active.load()||!RuntimeGlobalBonePoses::api.getPos){
      if(edge)Log("[POINTER-DRAG-v6.1.4] blocked focus=%d panel=%d hidden=%d story=%d active=%d",
        int(window&&GetForegroundWindow()==window),int(RuntimeControls::panel.open.load()),
        int(RuntimeControls::panel.modsHidden.load()),int(RuntimeControls::ProtectNativeAnimation()),int(active.load()));
      Reset();return;
    }
    if(grab.previewStart&&(!opened||!Setting(grab.package,"$drag_preview",1)))Reset();
    if(edge){
      Reset();
      if(!Acquire())return;
    }else if(opened&&!request.empty()&&(!grab.target.handle||grab.previewStart)){
      if(!grab.previewStart||now-grab.previewStart>=420)
        Preview(request,RuntimeControls::pointerPreviewKey,now);
    }
    V origin{},dir{};
    if(grab.previewStart){
      down=now-grab.previewStart<115;
    }else if(grab.target.handle){
      auto cam=grab.camera.Get();
      if(!Alive(cam)){Reset();return;}
      if(down&&!CursorRay(cam,origin,dir)){Reset();return;}
    }
    if(!grab.target.handle)return;
    auto root=grab.root.Get(),tr=grab.target.Get(),parent=grab.parent.Get();
    auto it=RuntimeGlobalBonePoses::roots.find(root);
    if(it==RuntimeGlobalBonePoses::roots.end()||!Alive(root)||!Alive(tr)||!Alive(parent)||
       !RuntimeShapes::ActiveInHierarchy(root)||
       !std::any_of(it->second.bindings.begin(),it->second.bindings.end(),[&](const Binding& b){
          return Matches(b)&&b.target.Get()==tr&&b.package==grab.package;
       })||!Setting(grab.package,"$drag_enabled",0)){Reset();return;}
    Undo();
    float cap=Tune(grab.package,"$drag_limit",.038f,.005f,.04f);
    const bool chen=it->second.character=="chen";
    const auto rig=scaleForRig(chen,chen?Tune(grab.package,"$drag_chen",1.25f,1.f,1.5f):1.f,cap,
                               Tune(grab.package,"$drag_return",20,9,40));
    cap=rig.cap;
    V goal{};
    if(grab.previewStart&&down){
      float gain=Tune(grab.package,"$drag_gain",.8f,.1f,1.5f);
      goal=V{0,std::min(cap,.024f*gain*rig.scale),0};
    }else if(down&&grab.held){
      V hit{};
      if(!plane(origin,dir,grab.anchor,grab.normal,hit)){Reset();return;}
      float gain=float(Setting(grab.package,"$drag_gain",.8));
      goal=limit(mul(transform(Scalar<Mat4>(methods.inverse,parent),sub(hit,grab.anchor),0),gain*rig.scale),cap);
    }else if(grab.held){
      grab.held=false;
      grab.velocity=limit(mul(grab.velocity,Tune(grab.package,"$drag_inertia",.55f,0.f,1.f)),cap*12.f);
      Log("[POINTER-DRAG] release distance=%.5f char=%s scale=%.2f",length(grab.offset),it->second.character.c_str(),rig.scale);
    }
    if(grab.held)spring(grab.offset,grab.velocity,goal,dt,Tune(grab.package,"$drag_follow",45,15,90));
    else EffDragMath::release(grab.offset,grab.velocity,dt,rig.rate,Tune(grab.package,"$drag_damping",.56f,.25f,1.f));
    grab.offset=limit(grab.offset,cap);
    if(!grab.held&&length(grab.offset)<.00005f&&length(grab.velocity)<.001f){Reset();return;}
    grab.baseline=RuntimeBones::ReadLocalPos(tr);
    grab.written=add(grab.baseline,limit(grab.offset,cap));
    RuntimeBones::WriteLocalPosition(tr,grab.written.data());
    grab.applied=true;
    if(!grab.reported&&length(grab.offset)>.001f){
      grab.reported=true;
      auto actual=RuntimeBones::ReadLocalPos(tr);
      Log("[POINTER-DRAG-v6.1.4] moved=%.5f error=%.6f",length(sub(actual,grab.baseline)),length(sub(actual,grab.written)));
    }
  } catch(...) {
    RuntimeCamera::EndDragView();
    try {Reset();} catch(...) {grab=Grab{};}
    Log("[POINTER-DRAG] cancelled after unavailable scene data");
  }
}
}
