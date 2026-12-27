#include <vector>
#include <unordered_set>
#include <unordered_map>
#include <string>
#include <functional>
#include <cassert>
#include <cstdio>
using EiemVariables=std::unordered_map<std::string,double>;
struct Owner{std::string id;};
struct Rule{std::string id;std::vector<std::string> characters;bool native=false;bool global=true;bool MatchesCharacter(const std::string& c)const{return characters[0]==c;}};
struct GlobalBonePoseRoute{Owner* owner;Rule* rule;std::vector<std::string> scopedShortChars;};
bool GlobalBonePoseRuleRunsOutsideCustomAnim(const GlobalBonePoseRoute& r,const EiemVariables&){return r.rule->native;}
namespace EiemControlProgram {namespace FaceRule{
std::string ShortCharacter(std::string s){return s;}
std::string NormalizeCharacter(std::string s){return s;}
}}
inline void ComputeGlobalBonePoseNonCustomFlags(
    const std::vector<GlobalBonePoseRoute>& routes,
    const std::function<const EiemVariables*(const std::string&)>& lookupValues,
    bool& outAny,bool& outAllChars,std::unordered_set<std::string>& outShortChars) noexcept {
  outAny=false;
  outAllChars=false;
  outShortChars.clear();
  for(const auto& route:routes){
    if(!route.rule||!route.owner)continue;
    const auto* vals=lookupValues(route.owner->id);
    // Pointer Drag uses when=false for registration only. Keep native pose writes off.
    const auto& pkg=route.owner->id;
    const bool dragRoute=(pkg=="EFF_Pointer_Drag" || pkg.rfind("EFF_Pointer_Drag_INSTANCE_",0)==0) &&
        (route.rule->id=="RulePointerDragTargets" || route.rule->id=="RulePointerArdelia");
    if(dragRoute){
      if(!vals)continue;
      const auto enabled=vals->find("$drag_enabled");
      if(enabled==vals->end() || enabled->second==0)continue;
    }else if(!vals||!GlobalBonePoseRuleRunsOutsideCustomAnim(route,*vals))continue;
    if(!route.rule->global){
      bool anyMatched=false;
      for(const auto& sc:route.scopedShortChars){
        if(route.rule->characters.empty()||route.rule->MatchesCharacter(sc)){
          outShortChars.insert(sc);
          anyMatched=true;
        }
      }
      if(anyMatched)outAny=true;
    }else if(!route.rule->characters.empty()){
      bool anyMatched=false;
      for(const auto& ch:route.rule->characters){
        const auto shortKey=EiemControlProgram::FaceRule::ShortCharacter(
            EiemControlProgram::FaceRule::NormalizeCharacter(ch));
        if(!shortKey.empty()){
          outShortChars.insert(shortKey);
          anyMatched=true;
        }
      }
      if(anyMatched)outAny=true;
    }else{
      outAny=true;
      outAllChars=true;
    }
  }
}
int main(){
 Owner o{"EFF_Pointer_Drag"}; Rule r{"RulePointerDragTargets",{}};
 EiemVariables vals{{"$drag_enabled",1}}; bool any,all;std::unordered_set<std::string> chars;
 auto run=[&](){ComputeGlobalBonePoseNonCustomFlags({{&o,&r}},[&](auto&){return &vals;},any,all,chars);};
 run();assert(any&&all);
 vals["$drag_enabled"]=0;run();assert(!any&&!all);
 vals["$drag_enabled"]=1;r.id="RulePointerArdelia";r.characters={"ardelia"};run();assert(any&&!all&&chars.count("ardelia"));
 o.id="Other";run();assert(!any);r.native=true;run();assert(any);r.global=false;run();assert(!any);
 puts("PASS registration enabled/disabled, character filter and unrelated rules");
}