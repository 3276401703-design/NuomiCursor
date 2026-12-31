#define NOMINMAX
#include <windows.h>
#include <wrl.h>
#include <dcomp.h>
#include <algorithm>
#include <shlwapi.h>
#include <WebView2.h>
#include <fstream>
#include <string>
using namespace Microsoft::WRL;
#ifdef NUOMI_PORTABLE
#include "portable.h"
#endif
#include "cursor.h"
#include "panel.h"
#include "shell.h"
#include "mirror.h"
#include "bench.h"
#include "fullscreen.h"
#include <chrono>
using Clock=std::chrono::steady_clock;
Clock::time_point lastPulse{};
bool bench=false;
HWND host;
bool userVisible=true,gamePaused=false;
bool visible=true,debugDrag=false,readyPage=false;
ComPtr<ICoreWebView2> web;
void applyCursor(){
 if(!readyPage)return;
 bool ok=cursorMode(visible);
 web->ExecuteScript(visible&&ok?L"window.__systemYarn=true":L"window.__systemYarn=false",nullptr);
 std::ofstream("cursor.log")<<"nativeYarn="<<(visible&&ok);
}
RECT bounds;
ComPtr<IDCompositionDevice> device;
ComPtr<IDCompositionTarget> target;
ComPtr<IDCompositionVisual> visual;
ComPtr<ICoreWebView2Controller> controller;


int wheel=0;
// Raw wheel notifications are copies. Button state is sampled asynchronously.
// No low-level mouse hook and no forwarding or injecting clicks.
void rawWheel(LPARAM data){
 RAWINPUT input{};UINT size=sizeof(input);
 if(GetRawInputData((HRAWINPUT)data,RID_INPUT,&input,&size,sizeof(RAWINPUTHEADER))==UINT(-1))return;
 if(visible&&input.header.dwType==RIM_TYPEMOUSE&&(input.data.mouse.usButtonFlags&RI_MOUSE_WHEEL))
  wheel-=SHORT(input.data.mouse.usButtonData);
}
// WebView2 can create a separate, unowned composition host in our browser process.
// Only touch the full-screen surface from this instance, never other apps or menus.
void syncInputTransparency(){
 if(!web)return;
 UINT32 browser=0;
 if(FAILED(web->get_BrowserProcessId(&browser))||!browser)return;
 EnumWindows([](HWND h,LPARAM id)->BOOL{
  DWORD pid=0;GetWindowThreadProcessId(h,&pid);
  if(pid!=DWORD(id))return TRUE;
  wchar_t cls[64]{};GetClassNameW(h,cls,64);
  RECT r{};GetWindowRect(h,&r);
  if(wcscmp(cls,L"Chrome_WidgetWin_1")||r.left!=bounds.left||r.top!=bounds.top||
     r.right-r.left!=bounds.right||r.bottom-r.top!=bounds.bottom)return TRUE;
  auto ex=GetWindowLongPtr(h,GWL_EXSTYLE);
  if(!(ex&WS_EX_NOREDIRECTIONBITMAP))return TRUE;
  constexpr LONG_PTR flags=WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_LAYERED;
  if((ex&flags)!=flags){
   SetWindowLongPtr(h,GWL_EXSTYLE,ex|flags);
   SetWindowPos(h,nullptr,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_NOACTIVATE|SWP_NOZORDER|SWP_FRAMECHANGED);
  }
  return TRUE;
 },browser);
}
void resize(){
 bounds={GetSystemMetrics(SM_XVIRTUALSCREEN),GetSystemMetrics(SM_YVIRTUALSCREEN),
         GetSystemMetrics(SM_CXVIRTUALSCREEN),GetSystemMetrics(SM_CYVIRTUALSCREEN)};
 SetWindowPos(host,HWND_TOPMOST,bounds.left,bounds.top,bounds.right,bounds.bottom,SWP_NOACTIVATE);
 if(controller)controller->put_Bounds({0,0,bounds.right,bounds.bottom});
}
bool down(int k){return GetAsyncKeyState(k)&0x8000;}
void update(POINT p,int mask){
 if(!readyPage||!visible)return;
 static Fallback fallback;
 static bool cancelled=false;
 if(!(mask&1))cancelled=false;
 else if(down(VK_ESCAPE))cancelled=true;
 bool dragging=(mask&1)&&!cancelled;
 DragImage icon=dragging?dragImage(p):DragImage{};
 const auto estimated=fallback.sample(p,dragging,icon.w>0);
 // Keep contact through the short gaps when Explorer rebuilds a drag image.
 static DragImage last{};
 static POINT previous{};
 static ULONGLONG seen=0;
 const auto now=GetTickCount64();
 if(!dragging){last={};icon={};}
 else if(icon.w){
  if(!last.w){
   if(IsIconic(host))ShowWindow(host,SW_SHOWNOACTIVATE);
   SetWindowPos(host,HWND_TOPMOST,0,0,0,0,SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE);
   syncInputTransparency();
  }
  last=icon;previous=p;seen=now;
 }else if(last.w&&now-seen<130){
  icon=last;icon.x+=p.x-previous.x;icon.y+=p.y-previous.y;
 }else last={};
 if(!icon.w)icon=estimated;
 static bool held=false;
 static POINT press{};
 if(dragging&&!held)press=p;
 held=dragging;
 mirror.update(host,bounds,p,press,icon);
 int item=icon.w>0;
 // Send one compact sample per frame. Do not parse new JS source on each tick.
 static bool previousIdle=false;
 static POINT oldPoint{};
 const bool idle=mask==0&&wheel==0&&!item;
 if(idle&&previousIdle&&oldPoint.x==p.x&&oldPoint.y==p.y)return;
 previousIdle=idle;oldPoint=p;
 wchar_t js[192];
 swprintf_s(js,L"[%d,%d,%d,%d,%d,%d,%d,%d,%d]",
 p.x-bounds.left,p.y-bounds.top,mask,wheel,item,icon.x-bounds.left,icon.y-bounds.top,icon.w,icon.h);
 wheel=0;web->PostWebMessageAsJson(js);
 static DWORD lastLog=0;
 if(debugDrag&&GetTickCount()-lastLog>=90){
  lastLog=GetTickCount();
  web->ExecuteScript(L"window.__petState()",Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
   [item,mask,icon](HRESULT,LPCWSTR data)->HRESULT{
    std::wofstream("drag.log",std::ios::app)<<mask<<" "<<item<<" "<<icon.x<<","<<icon.y<<" "<<(data?data:L"error")<<std::endl;return S_OK;
   }).Get());
 }
}
// If a WebView runtime update changes the window layout, give the desktop back
// immediately. Only test windows owned by this instance's renderer.
bool ownsHitTarget(HWND hit){
 UINT32 browser=0;
 if(!web||FAILED(web->get_BrowserProcessId(&browser))||!browser)return false;
 if(!hit)return false;
 HWND root=GetAncestor(hit,GA_ROOT);
 DWORD pid=0;GetWindowThreadProcessId(root,&pid);
 return root==host||pid==browser;
}
// Windows places each native popup above existing topmost windows, including
// nested context menus. Reorder only the pet, without changing focus or input.
bool isPopup(HWND menu){
 return menu && GetClassLongPtrW(menu,GCW_ATOM)==32768;
}
void aboveMenu(HWND menu){
 if(!visible||!readyPage||!isPopup(menu)||!IsWindowVisible(menu))return;
 for(HWND h=GetWindow(menu,GW_HWNDNEXT);h;h=GetWindow(h,GW_HWNDNEXT)){
  if(h==host){
   SetWindowPos(host,HWND_TOPMOST,0,0,0,0,
    SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOOWNERZORDER);
   break;
  }
  if(!(GetWindowLongPtrW(h,GWL_EXSTYLE)&WS_EX_TOPMOST))break;
 }
}
constexpr UINT popupOpened=WM_APP+12;
void CALLBACK onPopup(HWINEVENTHOOK,DWORD,HWND menu,LONG,LONG,DWORD,DWORD){
 if(visible&&menu)PostMessageW(host,popupOpened,0,reinterpret_cast<LPARAM>(menu));
}
void tick(){
 static auto lastCheck=Clock::time_point{};
 const auto now=Clock::now();
 if(now-lastCheck>std::chrono::milliseconds(400)){syncInputTransparency();lastCheck=now;}
 POINT p{};
 if(!visible||!GetCursorPos(&p))return;
 HWND hit=WindowFromPoint(p);
 if(ownsHitTarget(hit)){
  syncInputTransparency();
  hit=WindowFromPoint(p);
  if(ownsHitTarget(hit)){
   std::ofstream("startup.log")<<"Stopped: renderer received mouse hit";
   PostQuitMessage(1);return;
  }
 }
 // Cover popups whose opening event preceded the visibility change.
 static HWND lastHit=nullptr;
 static auto nextCheck=Clock::time_point{};
 if(hit!=lastHit||now>=nextCheck){
  lastHit=hit;
  nextCheck=now+std::chrono::milliseconds(100);
  if(isPopup(hit))aboveMenu(hit);
 }
 update(p,down(VK_LBUTTON)+2*down(VK_RBUTTON));
}
void refreshVisibility(bool initialize=false){
 const bool show=userVisible&&!gamePaused;
 if(show==visible&&!initialize)return;
 visible=show;
 wheel=0;
 mirror.reset();
 if(web)web->PostWebMessageAsJson(show?L"true":L"false");
 if(!show)SetTimer(host,1,300,nullptr);
 else SetTimer(host,1,40,nullptr);
 applyCursor();
 if(show)syncInputTransparency();
 ShowWindow(host,show?SW_SHOWNOACTIVATE:SW_HIDE);
 if(controller)controller->put_IsVisible(show);
}
LRESULT CALLBACK wnd(HWND h,UINT m,WPARAM w,LPARAM l){
 switch(m){
 case popupOpened:aboveMenu(reinterpret_cast<HWND>(l));return 0;
 case WM_NCHITTEST:return HTTRANSPARENT;
 case WM_DISPLAYCHANGE:resize();return 0;
 case WM_INPUT:rawWheel(l);break;
 case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
 case WM_TIMER:{
  static auto nextGameCheck=Clock::time_point{};
  auto now=Clock::now();
  if(userVisible&&now>=nextGameCheck){
   gamePaused=fullscreenGame();
   refreshVisibility();
   nextGameCheck=now+std::chrono::milliseconds(450);
  }
  if(visible&&now-lastPulse>std::chrono::milliseconds(32))tick();
  return 0;
 }
 case WM_APP+13:
  userVisible=true;
  gamePaused=fullscreenGame();
  refreshVisibility();
  return 0;
 case WM_HOTKEY:
  if(w==1){PostQuitMessage(0);return 0;}
  userVisible=!userVisible;
  gamePaused=userVisible&&fullscreenGame();
  refreshVisibility();

  return 0;
 case WM_DESTROY:mirror.reset();PostQuitMessage(0);return 0;
 }
 return DefWindowProc(h,m,w,l);
}
#define CHECK(expr) do{ HRESULT hr_=(expr);if(FAILED(hr_)){std::ofstream("startup.log")<<__LINE__<<" HRESULT "<<std::hex<<hr_;PostQuitMessage(1);return hr_;}}while(0)
HRESULT ready(HRESULT result,ICoreWebView2CompositionController* cc){
 CHECK(result);
 CHECK(cc->QueryInterface(IID_PPV_ARGS(&controller)));
 ComPtr<ICoreWebView2Controller2> c2;
 CHECK(controller.As(&c2));
 CHECK(c2->put_DefaultBackgroundColor({0,0,0,0}));
 ComPtr<ICoreWebView2Controller4> drops;
 if(SUCCEEDED(controller.As(&drops)))drops->put_AllowExternalDrop(FALSE);
 EnableWindow(host,FALSE);
 CHECK(cc->put_RootVisualTarget(visual.Get()));
 CHECK(device->Commit());
 resize();
 CHECK(controller->get_CoreWebView2(&web));
 EventRegistrationToken token;
 web->add_WebMessageReceived(Callback<ICoreWebView2WebMessageReceivedEventHandler>(
  [](ICoreWebView2*,ICoreWebView2WebMessageReceivedEventArgs* args)->HRESULT{
   LPWSTR data=nullptr;
   if(SUCCEEDED(args->TryGetWebMessageAsString(&data))){
    if(data&&data[0]==L'f'&&data[1]==0&&readyPage&&visible){
     const auto now=Clock::now();
     if(now-lastPulse>std::chrono::milliseconds(2)){
      lastPulse=now;tick();
     }
    }
    if(bench&&data&&data[0]==L'{')std::wofstream("bench.log",std::ios::app)<<data<<std::endl;
    CoTaskMemFree(data);
   }
   return S_OK;
  }).Get(),&token);
 CHECK(web->add_NavigationCompleted(Callback<ICoreWebView2NavigationCompletedEventHandler>(
 [](ICoreWebView2* v,ICoreWebView2NavigationCompletedEventArgs*)->HRESULT{
  EnableWindow(host,FALSE);syncInputTransparency();

  POINT p{};GetCursorPos(&p);
  std::ofstream("startup.log")<<"passThrough="<<(!ownsHitTarget(WindowFromPoint(p)))<<"\n";
  return v->ExecuteScript(L"[typeof __desktopUpdate,innerWidth,innerHeight,devicePixelRatio,typeof stage.onpointerdown,getComputedStyle(document.body).backgroundColor,document.querySelector('#err').hidden,window.__petState()[0]]",
    Callback<ICoreWebView2ExecuteScriptCompletedHandler>([](HRESULT,LPCWSTR value)->HRESULT{
     if(value&&wcsstr(value,L"true,80]")){
      readyPage=true;
      gamePaused=fullscreenGame();
      refreshVisibility(true);
      if(bench)web->ExecuteScript(measureScript,nullptr);
     }
     std::wofstream("layout.log")<<(value?value:L"error");return S_OK;
    }).Get());
 }).Get(),&token));
#ifdef NUOMI_PORTABLE
 CHECK(servePage(web.Get()));
 auto url=pageURL;
#else
 wchar_t path[MAX_PATH],url[2048];DWORD size=2048;
 GetFullPathName(L"desktop.html",MAX_PATH,path,nullptr);
 CHECK(UrlCreateFromPath(path,url,&size,0));
#endif
 CHECK(controller->put_IsVisible(visible));
 if(visible)ShowWindow(host,SW_SHOWNOACTIVATE);
 return web->Navigate(url);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR args,int){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 if(wcsncmp(args,L"--cursor ",9)==0)return cursorMain(wcstoul(args+9,nullptr,10));
 bench=!wcsncmp(args,L"--bench",7);
 debugDrag=!wcsncmp(args,L"--test",6);
#ifdef NUOMI_PORTABLE
 if(!wcscmp(args,L"--check-runtime")){
  LPWSTR ver=nullptr;
  HRESULT result=GetAvailableCoreWebView2BrowserVersionString(nullptr,&ver);
  CoTaskMemFree(ver);
  return SUCCEEDED(result)?0:1;
 }
#endif
 int action=!*args?panel::choose(instance):!wcscmp(args,L"--quit")?panel::restore:panel::start;
 if(action==IDCANCEL)return 0;
 if(action==panel::restore){
  if(HWND other=panel::running()){
   DWORD pid=0;GetWindowThreadProcessId(other,&pid);
   HANDLE process=OpenProcess(SYNCHRONIZE,FALSE,pid);
   PostMessageW(other,WM_CLOSE,0,0);
   if(process){
    DWORD wait=WaitForSingleObject(process,4000);CloseHandle(process);
    if(wait!=WAIT_OBJECT_0)return 2;
   }
  }
  return 0;
 }
 HANDLE single=CreateMutex(nullptr,FALSE,L"Local\\NuomiDesktopHtmlV1");
 if(!single)return 1;
 if(GetLastError()==ERROR_ALREADY_EXISTS){
  HWND other=panel::running();
  if(!other||bench||debugDrag)return 0;
  PostMessageW(other,WM_APP+13,0,0);
  return 0;
 }
#ifdef NUOMI_PORTABLE
 if(!preparePortable())return 1;
#else
 wchar_t path[MAX_PATH];GetModuleFileName(nullptr,path,MAX_PATH);PathRemoveFileSpec(path);SetCurrentDirectory(path);
#endif
 CHECK(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED));
 WNDCLASS wc{};wc.hInstance=instance;wc.lpfnWndProc=wnd;wc.lpszClassName=L"NuomiDesktopHTML";RegisterClass(&wc);
 host=CreateWindowEx(WS_EX_LAYERED|WS_EX_NOREDIRECTIONBITMAP|WS_EX_TRANSPARENT|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TOPMOST,
 wc.lpszClassName,L"糯米",WS_POPUP|WS_DISABLED,0,0,1,1,nullptr,nullptr,instance,nullptr);
 SetLayeredWindowAttributes(host,0,255,LWA_ALPHA); resize();
 CHECK(DCompositionCreateDevice(nullptr,IID_PPV_ARGS(&device)));
 CHECK(device->CreateTargetForHwnd(host,TRUE,&target));
 CHECK(device->CreateVisual(&visual));
 CHECK(target->SetRoot(visual.Get()));
 RegisterHotKey(host,1,MOD_CONTROL|MOD_SHIFT|MOD_NOREPEAT,'Q');
 RegisterHotKey(host,2,MOD_NOREPEAT,VK_F9);
 RAWINPUTDEVICE raw={1,2,RIDEV_INPUTSINK,host};
 RegisterRawInputDevices(&raw,1,sizeof(raw));
 wchar_t profile[32768]{};
 DWORD length=GetFullPathNameW(L"profile",32768,profile,nullptr);
 if(!length||length>=32768)return 1;
 HRESULT startup=CreateCoreWebView2EnvironmentWithOptions(nullptr,profile,nullptr,
 Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
 [](HRESULT result,ICoreWebView2Environment* env)->HRESULT{
  CHECK(result);
#ifdef NUOMI_PORTABLE
  pageEnvironment=env;
#endif
  ComPtr<ICoreWebView2Environment3> e;
  CHECK(env->QueryInterface(IID_PPV_ARGS(&e)));
  CHECK(e->CreateCoreWebView2CompositionController(host,
    Callback<ICoreWebView2CreateCoreWebView2CompositionControllerCompletedHandler>(ready).Get()));
  return S_OK;
 }).Get());
 CHECK(startup);
 auto menuEvents=SetWinEventHook(EVENT_SYSTEM_MENUPOPUPSTART,EVENT_SYSTEM_MENUPOPUPSTART,
    nullptr,onPopup,0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
 MSG msg{};while(GetMessage(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessage(&msg);}
 if(menuEvents)UnhookWinEvent(menuEvents);
 mirror.reset();if(guard)cursorMode(false);

 if(controller)controller->Close();
 return int(msg.wParam);
}
