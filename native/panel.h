#pragma once
#include <commctrl.h>
#pragma comment(lib,"comctl32.lib")
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace panel {
constexpr int start=101,restore=102;
constexpr auto title=L"糯米 · 桌面指针";
HWND running(){return FindWindowW(L"NuomiDesktopHTML",L"糯米");}
int state(){
 HWND app=running();
 return !app ? 0 : IsWindowVisible(app) ? 1 : 2;
}
PCWSTR heading(int current){
 return current==1 ? L"正在使用糯米" : current==2 ? L"糯米已隐藏" : L"正在使用系统鼠标";
}
HRESULT CALLBACK refresh(HWND dialog,UINT notice,WPARAM,LPARAM,LONG_PTR context){
 if(notice!=TDN_CREATED&&notice!=TDN_TIMER)return S_OK;
 auto& previous=*reinterpret_cast<int*>(context);
 int current=state();
 if(previous==current)return S_OK;
 previous=current;
 SendMessageW(dialog,TDM_SET_ELEMENT_TEXT,TDE_MAIN_INSTRUCTION,reinterpret_cast<LPARAM>(heading(current)));
 SendMessageW(dialog,TDM_ENABLE_BUTTON,start,current!=1);
 SendMessageW(dialog,TDM_ENABLE_BUTTON,restore,current!=0);
 return S_OK;
}
int choose(HINSTANCE instance){
 if(HWND other=FindWindowW(L"#32770",title)){
  if(IsIconic(other))ShowWindow(other,SW_RESTORE);
  SetForegroundWindow(other);
  return IDCANCEL;
 }
 const TASKDIALOG_BUTTON actions[]={
  {start,L"启动糯米\n显示猫咪和毛线球指针"},
  {restore,L"恢复系统鼠标\n退出糯米，恢复原来的指针"}
 };
 int current=state(),previous=-1,result=IDCANCEL;
 TASKDIALOGCONFIG cfg{sizeof(cfg)};
 cfg.hInstance=instance;
 cfg.dwFlags=TDF_USE_COMMAND_LINKS|TDF_ALLOW_DIALOG_CANCELLATION|TDF_CALLBACK_TIMER|TDF_USE_HICON_MAIN;
 cfg.hMainIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));
 if(!cfg.hMainIcon)cfg.hMainIcon=LoadIconW(nullptr,IDI_APPLICATION);
 cfg.pszWindowTitle=title;
 cfg.pszMainInstruction=heading(current);
 cfg.pszFooter=L"F9  隐藏或显示       Ctrl + Shift + Q  退出";
 cfg.cButtons=2;cfg.pButtons=actions;
 cfg.nDefaultButton=current==1?restore:start;
 cfg.pfCallback=refresh;cfg.lpCallbackData=reinterpret_cast<LONG_PTR>(&previous);
 cfg.cxWidth=235;
 if(FAILED(TaskDialogIndirect(&cfg,&result,nullptr,nullptr))){
  MessageBoxW(nullptr,L"指针控制面板启动失败。请重新打开糯米。",title,MB_OK|MB_ICONERROR);
  return IDCANCEL;
 }
 return result;
}
}
