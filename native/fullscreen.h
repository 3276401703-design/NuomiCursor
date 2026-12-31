#pragma once
#include <shellapi.h>
// Only pause for the Windows full-screen D3D signal or a known game
// window class covering its monitor. Ordinary maximized windows stay active.
bool fullscreenGame(){
 HWND front=GetForegroundWindow();
 if(!front||IsIconic(front)||!IsWindowVisible(front)||front==GetShellWindow())return false;
 QUERY_USER_NOTIFICATION_STATE state{};
 if(SUCCEEDED(SHQueryUserNotificationState(&state))&&state==QUNS_RUNNING_D3D_FULL_SCREEN)return true;
 RECT r{};MONITORINFO m{sizeof(m)};
 if(!GetWindowRect(front,&r)||!GetMonitorInfo(MonitorFromWindow(front,MONITOR_DEFAULTTONEAREST),&m))return false;
 if(r.left>m.rcMonitor.left||r.top>m.rcMonitor.top||
    r.right<m.rcMonitor.right||r.bottom<m.rcMonitor.bottom||(GetWindowLongPtr(front,GWL_STYLE)&WS_CAPTION))return false;
 wchar_t cls[128]{};GetClassNameW(front,cls,128);
 for(auto game:{L"UnityWndClass",L"UnrealWindow",L"GLFW30",L"LWJGL",L"SDL_app",L"SDL3_app",L"Valve001",L"Godot"})
  if(!wcscmp(cls,game))return true;
 return false;
}
