#pragma once
// A transparent, click-through DWM target at the bottom of the app stack.
// Paint only a small patch over Explorer's original drag visual. Desktop icons
// may be in a WorkerW above the wallpaper, so composite both surfaces in order.
struct DesktopLayer{
 HWND panel=nullptr,icons=nullptr;
 HTHUMBNAIL wallpaper=nullptr,items=nullptr;
 RECT desktop{},patch{};
 void reset(){
  if(items)DwmUnregisterThumbnail(items);
  if(wallpaper)DwmUnregisterThumbnail(wallpaper);
  if(panel)DestroyWindow(panel);
  panel=icons=nullptr;items=wallpaper=nullptr;patch={};
 }
 bool bind(HWND src,HTHUMBNAIL& layer){
  RECT r{};SIZE size{};
  return GetWindowRect(src,&r)&&EqualRect(&r,&desktop)&&
   SUCCEEDED(DwmRegisterThumbnail(panel,src,&layer))&&
   SUCCEEDED(DwmQueryThumbnailSourceSize(layer,&size))&&
   size.cx==desktop.right-desktop.left&&size.cy==desktop.bottom-desktop.top;
 }
 bool init(){
  HWND shell=GetShellWindow();
  if(!shell||!GetWindowRect(shell,&desktop)||IsRectEmpty(&desktop))return false;
  DWORD shellPid=0;GetWindowThreadProcessId(shell,&shellPid);
  struct Lookup{DWORD pid;HWND result;} lookup{shellPid,nullptr};
  EnumWindows([](HWND h,LPARAM ctx)->BOOL{
   auto& find=*reinterpret_cast<Lookup*>(ctx);
   DWORD pid=0;GetWindowThreadProcessId(h,&pid);
   if(pid!=find.pid||!IsWindowVisible(h))return TRUE;
   wchar_t cls[32]{};GetClassNameW(h,cls,32);
   if(wcscmp(cls,L"WorkerW")&&wcscmp(cls,L"Progman"))return TRUE;
   HWND view=FindWindowExW(h,nullptr,L"SHELLDLL_DefView",nullptr);
   if(!view||!FindWindowExW(view,nullptr,L"SysListView32",nullptr))return TRUE;
   find.result=h;return FALSE;
  },reinterpret_cast<LPARAM>(&lookup));
  icons=lookup.result;
  if(!icons)return false;
  panel=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TRANSPARENT|WS_EX_LAYERED|WS_EX_NOREDIRECTIONBITMAP,
    L"STATIC",L"",WS_POPUP|WS_DISABLED,0,0,1,1,nullptr,nullptr,GetModuleHandle(nullptr),nullptr);
  if(!panel||!SetLayeredWindowAttributes(panel,0,255,LWA_ALPHA))return false;
  if(icons!=shell&&!bind(shell,wallpaper))return false;
  return bind(icons,items);
 }
 bool show(RECT ghost){
  if(!panel&&!init())return false;
  if(!IsWindowVisible(icons))return false;
  RECT target{};
  if(!IntersectRect(&target,&ghost,&desktop))return false;
  if(target.left>=patch.left&&target.top>=patch.top&&target.right<=patch.right&&target.bottom<=patch.bottom)return true;
  // Leave a margin for very fast motion without repositioning every frame.
  InflateRect(&target,112,112);
  IntersectRect(&patch,&target,&desktop);
  LONG width=patch.right-patch.left,height=patch.bottom-patch.top;
  DWM_THUMBNAIL_PROPERTIES props{};
  props.dwFlags=DWM_TNP_RECTSOURCE|DWM_TNP_RECTDESTINATION|DWM_TNP_VISIBLE;
  props.rcSource=patch;OffsetRect(&props.rcSource,-desktop.left,-desktop.top);
  props.rcDestination={0,0,width,height};props.fVisible=TRUE;
  if(wallpaper&&FAILED(DwmUpdateThumbnailProperties(wallpaper,&props)))return false;
  if(FAILED(DwmUpdateThumbnailProperties(items,&props)))return false;
  return SetWindowPos(panel,HWND_BOTTOM,patch.left,patch.top,width,height,SWP_NOACTIVATE|SWP_SHOWWINDOW|SWP_NOOWNERZORDER|(IsWindowVisible(panel)?SWP_NOZORDER:0));
 }
} desktopLayer;
