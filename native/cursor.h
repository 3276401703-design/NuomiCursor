#pragma once
// The helper owns the temporary arrow and the original copy. Parent exit (including a crash)
// wakes it even if the UI thread was stopped before normal shutdown.
HANDLE useYarn, useArrow, cursorDone, guard;
int cursorMain(DWORD parent){
 HANDLE owner=OpenProcess(SYNCHRONIZE,FALSE,parent);
 if(!owner)return 2;
 HANDLE events[]={owner,OpenEvent(SYNCHRONIZE,FALSE,L"Local\\NuomiUseYarn"),
                       OpenEvent(SYNCHRONIZE,FALSE,L"Local\\NuomiUseArrow")};
 HANDLE done=OpenEvent(EVENT_MODIFY_STATE,FALSE,L"Local\\NuomiCursorDone");
 HCURSOR backup=CopyCursor(LoadCursor(nullptr,IDC_ARROW));
#ifdef NUOMI_PORTABLE
 HCURSOR yarn=(HCURSOR)LoadImageW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(102),IMAGE_CURSOR,GetSystemMetrics(SM_CXCURSOR),GetSystemMetrics(SM_CYCURSOR),0);
#else
 HCURSOR yarn=(HCURSOR)LoadImage(nullptr,L"yarn.cur",IMAGE_CURSOR,GetSystemMetrics(SM_CXCURSOR),GetSystemMetrics(SM_CYCURSOR),LR_LOADFROMFILE);
#endif
 if(!backup||!yarn||!done||!events[1]||!events[2])return 3;
 bool active=false;
 for(;;){
  auto cmd=WaitForMultipleObjects(3,events,FALSE,INFINITE);
  bool enable=cmd==WAIT_OBJECT_0+1;
  if(enable!=active){
   HCURSOR copy=CopyCursor(enable?yarn:backup);
   if(copy&&SetSystemCursor(copy,32512))active=enable;
   else if(!enable)SystemParametersInfo(SPI_SETCURSORS,0,nullptr,0);
  }
  if(cmd==WAIT_OBJECT_0||cmd==WAIT_FAILED)break;
  if(enable==active)SetEvent(done);
 }
 return 0;
}
bool cursorMode(bool show){
 if(!guard){
  if(!show)return false;
  useYarn=CreateEvent(nullptr,FALSE,FALSE,L"Local\\NuomiUseYarn");
  useArrow=CreateEvent(nullptr,FALSE,FALSE,L"Local\\NuomiUseArrow");
  cursorDone=CreateEvent(nullptr,FALSE,FALSE,L"Local\\NuomiCursorDone");
  wchar_t exe[MAX_PATH],cmd[512];GetModuleFileName(nullptr,exe,MAX_PATH);
  swprintf_s(cmd,L"\"%s\" --cursor %lu",exe,GetCurrentProcessId());
  STARTUPINFO si{sizeof(si)};PROCESS_INFORMATION pi{};
  if(!CreateProcess(exe,cmd,nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi))return false;
  CloseHandle(pi.hThread);guard=pi.hProcess;
 }
 ResetEvent(cursorDone);SetEvent(show?useYarn:useArrow);
 HANDLE handles[]={cursorDone,guard};
 return WaitForMultipleObjects(2,handles,FALSE,1500)==WAIT_OBJECT_0;
}
