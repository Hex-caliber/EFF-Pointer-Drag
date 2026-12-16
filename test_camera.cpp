#include <cassert>
#include <string>
#include <vector>
#include <atomic>
#include <cstdio>
using HWND=int;
int VK_LCONTROL=1,VK_LMENU=2,VK_RMENU=3,VK_MENU=4;
bool keys[6]{},blocked=false,enabled=true,option=true,hook=false;
int GetKeyState(int k){return keys[k]?0x8000:0;}
int GetAsyncKeyState(int){return 0;}
int GetForegroundWindow(){return 1;}
int GetTickCount64(){return 42;}
namespace RuntimeControls{
struct {std::atomic<int> gameWindow{1},editingText{0};} panel;
bool nativeSceneLoading=false;
struct Entry{std::string id;}; Entry pkg{"EFF_Pointer_Drag"},rule{"RulePointerDragTargets"};
struct Route{Entry *owner,*rule;};std::vector<Route> globalBonePoses={{&pkg,&rule}};
}
namespace RuntimeStage{
bool ui=false,stage=false;
bool HasActiveUIModel(){return ui;}
bool HasAnyActiveStage(){return stage;}
int SceneTransitionRevision(){return 7;}
}
namespace Gizmo{struct GameInputInterceptor{
static GameInputInterceptor& Instance(){static GameInputInterceptor x;return x;}
void SetDragCameraLock(HWND,bool active){hook=active;}
};}
bool Setting(const std::string&,std::string key,int){return key=="$drag_enabled"?enabled:option;}
namespace RuntimeCamera{
bool installed=true,hasPendingPose=false;
struct {bool active=false;} lease;
struct {int request=0,scene=0;} dragView;
void EndDragView(){hook=false;dragView.request=0;}
bool Blocked(){return blocked;}
bool DragKeys(){
  auto held=[](int vk){return ((GetKeyState(vk)|GetAsyncKeyState(vk))&0x8000)!=0;};
  return held(VK_LCONTROL)&&(held(VK_LMENU)||held(VK_RMENU)||held(VK_MENU));
}
bool WorldViewAllowed(){
  auto game=RuntimeControls::panel.gameWindow.load();
  return installed && game && GetForegroundWindow()==game && !RuntimeControls::panel.editingText.load() &&
    !hasPendingPose && !lease.active && !Blocked() && !RuntimeStage::HasActiveUIModel() &&
    !RuntimeStage::HasAnyActiveStage() && !RuntimeControls::nativeSceneLoading;
}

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
int main(){
 auto check=[](bool expected,bool focus=true){
  UpdateWorldLock(1,focus);assert(hook==expected);assert(bool(RuntimeCamera::dragView.request)==expected);};
 keys[2]=true;check(false);keys[5]=true;check(false);
 keys[1]=true;check(true);keys[2]=false;check(false);
 keys[3]=true;check(true);keys[1]=false;check(false);
 keys[1]=true;check(true);check(false,false);
 option=false;check(false);option=true;check(true);
 RuntimeStage::ui=true;check(false);RuntimeStage::ui=false;
 RuntimeStage::stage=true;check(false);RuntimeStage::stage=false;
 blocked=true;check(false);blocked=false;check(true);
 enabled=false;check(false);enabled=true;check(true);
 RuntimeControls::nativeSceneLoading=true;check(false);
 puts("PASS Alt, left Ctrl, release, focus, switch, UI, Stage, blocked, disabled, loading");
}