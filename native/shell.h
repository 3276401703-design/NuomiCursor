#pragma once
// Observe only the shell's visible drag image. Never get a file name, register a drop
// target or touch the data object. All coordinates below are physical screen pixels.
struct DragImage {
 int x=0,y=0,w=0,h=0; HWND source=nullptr;
};
DragImage dragImage(POINT mouse){
 static HWND ghost=nullptr;
 wchar_t type[64]{};if(ghost)GetClassNameW(ghost,type,64);
 if(!ghost||!IsWindowVisible(ghost)||wcscmp(type,L"SysDragImage")){
  ghost=nullptr;
  EnumWindows([](HWND h,LPARAM arg)->BOOL{
   POINT p=*reinterpret_cast<POINT*>(arg);
   if(!IsWindowVisible(h))return TRUE;
   wchar_t name[64]{};GetClassNameW(h,name,64);
   if(wcscmp(name,L"SysDragImage"))return TRUE;
   RECT r{};if(!GetWindowRect(h,&r)||IsRectEmpty(&r))return TRUE;
   InflateRect(&r,192,192);if(!PtInRect(&r,p))return TRUE;
   ghost=h;return FALSE;
  },reinterpret_cast<LPARAM>(&mouse));
 }
 RECT r{};
 if(!ghost||!IsWindowVisible(ghost)||!GetWindowRect(ghost,&r))return {};
 int w=r.right-r.left,h=r.bottom-r.top;
 UINT dpi=GetDpiForWindow(ghost);
 if(!dpi)dpi=96;
 const int cell=GetSystemMetricsForDpi(SM_CXICONSPACING,dpi);
 const int pad=std::max(cell,192);
 if(w<8||h<8||mouse.x<r.left-pad||mouse.x>r.right+pad||
    mouse.y<r.top-pad||mouse.y>r.bottom+pad){ghost=nullptr;return {};}
 // Desktop drags reserve a wide band for the drop description; the actual
 // first icon is centered in the leading icon cell, above its label.
 const bool labeled=w>cell*2 && h>cell*3/4;
 // Explorer also uses a thumbnail tile with a reserved caption strip.
 if(labeled&&h>cell*1.4){
  const int tile=std::min({w,h,128});
  return {r.left+tile/2,r.top+tile/2,tile,tile,ghost};
 }
 const int side=std::min({w,h,MulDiv(48,dpi,96)});
 int x=r.left+(labeled?cell:std::min(w,h))/2;
 int y=r.top+(labeled?side/2+MulDiv(2,dpi,96):h/2);
 return {x,y,side,side,ghost};
}





// For desktop configurations without a visible drag image, hit-test the original
// desktop list item only after substantial movement. No queries on simple clicks.
#include <oleacc.h>
#include <UIAutomation.h>
#include <atomic>
#include <thread>
struct Fallback {
 POINT origin{};
 HWND list=nullptr;
 bool held=false,probed=false,desktop=false;
 ULONGLONG pressed=0;
 unsigned serial=0;
 std::atomic<unsigned> found{0};
 DragImage sample(POINT p,bool down,bool haveImage){
  if(!down){held=false;return {};}
  if(!held){
   held=true;pressed=GetTickCount64();desktop=false;origin=p;probed=false;++serial;list=nullptr;
   HWND win=WindowFromPoint(p);
   wchar_t cls[64]{},root[64]{};
   GetClassNameW(win,cls,64);
   GetClassNameW(GetAncestor(win,GA_ROOT),root,64);
   if(!wcscmp(cls,L"SysListView32")&&(!wcscmp(root,L"Progman")||!wcscmp(root,L"WorkerW"))){desktop=true;list=win;}
   else if(!wcscmp(root,L"CabinetWClass")||!wcscmp(root,L"ExploreWClass"))list=win;
  }
  if(!list||haveImage)return {};
  if(!probed&&(GetTickCount64()-pressed>=215||(desktop&&(abs(p.x-origin.x)>7||abs(p.y-origin.y)>7)))){
   probed=true;
   std::thread([this,hw=list,start=origin,id=serial,isDesk=desktop]{
    if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)))return;
    {
     if(!isDesk){
      ComPtr<IUIAutomation> ui;
      if(SUCCEEDED(CoCreateInstance(CLSID_CUIAutomation,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&ui)))){
       ComPtr<IUIAutomationElement> el;ComPtr<IUIAutomationTreeWalker> tree;
       ui->ElementFromPoint(start,&el);ui->get_ControlViewWalker(&tree);
       DWORD shellPid=0;GetWindowThreadProcessId(hw,&shellPid);
       for(int j=0;el&&tree&&j<6;++j){
        int pid=0,kind=0;el->get_CurrentProcessId(&pid);el->get_CurrentControlType(&kind);
        if(DWORD(pid)!=shellPid)break;
        if(kind==UIA_ListItemControlTypeId||kind==UIA_DataItemControlTypeId){found.store(id);break;}
        ComPtr<IUIAutomationElement> up;tree->GetParentElement(el.Get(),&up);el=up;
       }
      }
     }else{
     ComPtr<IAccessible> acc;
     if(SUCCEEDED(AccessibleObjectFromWindow(hw,OBJID_CLIENT,IID_PPV_ARGS(&acc)))){
      VARIANT child{};
      if(SUCCEEDED(acc->accHitTest(start.x,start.y,&child))&&
         ((child.vt==VT_I4&&child.lVal>0)||child.vt==VT_DISPATCH))found.store(id);
      VariantClear(&child);
     }
     }
    }
    CoUninitialize();
   }).detach();
  }
  if(!probed||found.load()!=serial)return {};
  int side=MulDiv(desktop?48:58,GetDpiForWindow(list),96);
  return {p.x,p.y,side,side,nullptr};
 }
};



