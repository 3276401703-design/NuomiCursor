#pragma once
#include <dwmapi.h>
#include <cmath>
#include <chrono>
#include "desktop-layer.h"

// Mirror the actual, short-lived Explorer visual. Only the DWM destination
// lags. The mouse and the Shell's native drag/drop operation remain independent.
class DragMirror {
 HWND source=nullptr;
 HTHUMBNAIL thumb=nullptr;
 DWORD owner=0;
 bool lowered=false,topmost=false;
 double x=0,y=0,vx=0,vy=0;
 using Timer=std::chrono::steady_clock;
 Timer::time_point previous{};
 static constexpr UINT zFlags=SWP_NOSIZE|SWP_NOMOVE|SWP_NOACTIVATE|SWP_NOOWNERZORDER;
 bool valid() const {
  wchar_t cls[48]{};DWORD pid=0;
  if(!source||!GetClassNameW(source,cls,48)||wcscmp(cls,L"SysDragImage"))return false;
  GetWindowThreadProcessId(source,&pid);
  return pid&&pid==owner;
 }
 void spring(POINT p,double dpi){
  auto now=Timer::now();
  double dt=std::clamp(std::chrono::duration<double>(now-previous).count(),.001,.05);
  previous=now;
  // Critically damped, approximately 250 ms behind a constant-speed target.
  // Keep a small gap around the hotspot, like the HTML push action.
  double dx=p.x-x,dy=p.y-y,d=std::hypot(dx,dy);
  const double gap=54*dpi,limit=235*dpi;
  double ratio=d>gap?gap/d:1;
  double tx=p.x-dx*ratio,ty=p.y-dy*ratio;
  const double k=8.0,fade=std::exp(-k*dt);
  auto step=[&](double& pos,double& vel,double aim){
   double e=pos-aim,b=vel+k*e;
   pos=aim+(e+b*dt)*fade;
   vel=(vel-k*b*dt)*fade;
  };
  step(x,vx,tx);step(y,vy,ty);
  dx=p.x-x;dy=p.y-y;d=std::hypot(dx,dy);
  if(d>limit){x=p.x-dx*limit/d;y=p.y-dy*limit/d;}
 }
public:
 void reset(){
  desktopLayer.reset();
  if(lowered&&valid())
   SetWindowPos(source,topmost?HWND_TOPMOST:HWND_TOP,0,0,0,0,zFlags);
  if(thumb)DwmUnregisterThumbnail(thumb);
  source=nullptr;thumb=nullptr;owner=0;lowered=false;
 }
 void update(HWND host,RECT bounds,POINT mouse,POINT press,DragImage& icon){
  if(source!=icon.source)reset();
  if(!icon.source)return;
  RECT r{};
  if(!GetWindowRect(icon.source,&r)||!IsWindowVisible(icon.source)){reset();return;}
  if(!source){
   source=icon.source;
   DWORD shell=0;GetWindowThreadProcessId(source,&owner);
   GetWindowThreadProcessId(GetShellWindow(),&shell);
   if(!valid()||shell!=owner)return;
   topmost=(GetWindowLongPtr(source,GWL_EXSTYLE)&WS_EX_TOPMOST)!=0;
   if(FAILED(DwmRegisterThumbnail(host,source,&thumb)))return;
   x=press.x;y=press.y;vx=vy=0;previous=Timer::now();
  }
  if(!thumb||!valid())return;
  double dpi=GetDpiForWindow(host)/96.;
  spring(mouse,dpi);
  SIZE size{};
  if(FAILED(DwmQueryThumbnailSourceSize(thumb,&size))||size.cx<=0||size.cy<=0){reset();return;}
  // Keep the source aspect ratio, including selection badges and drop hints.
  double scale=std::min(1.,58*dpi/std::max(1,icon.w));
  int w=std::max(1,int(std::round(icon.w*scale))),h=std::max(1,int(std::round(icon.h*scale)));
  int cx=std::clamp(int(std::round(x)),int(bounds.left+w/2),int(bounds.left+bounds.right-w/2));
  int cy=std::clamp(int(std::round(y)),int(bounds.top+h/2),int(bounds.top+bounds.bottom-h/2));
  int left=cx-bounds.left-int(std::round((icon.x-r.left)*scale));
  int top=cy-bounds.top-int(std::round((icon.y-r.top)*scale));
  DWM_THUMBNAIL_PROPERTIES prop{};
  prop.dwFlags=DWM_TNP_RECTDESTINATION|DWM_TNP_VISIBLE|DWM_TNP_OPACITY;
  prop.rcDestination={left,top,left+LONG(std::round(size.cx*scale)),top+LONG(std::round(size.cy*scale))};
  prop.fVisible=TRUE;prop.opacity=255;
  if(FAILED(DwmUpdateThumbnailProperties(thumb,&prop))){reset();return;}
  if(!desktopLayer.show(r)){
   // Fall back to the unmodified shell visual for the rest of this drag.
   // Never substitute a wallpaper-only layer or retry a failing bind each frame.
   reset();source=icon.source;return;
  }
  if(!lowered||(GetWindowLongPtr(source,GWL_EXSTYLE)&WS_EX_TOPMOST)){
   if(!SetWindowPos(source,HWND_BOTTOM,0,0,0,0,zFlags)){reset();return;}
   lowered=true;
  }
  icon.x=cx;icon.y=cy;icon.w=w;icon.h=h;
 }
} mirror;
