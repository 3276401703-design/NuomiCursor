#pragma once
#include <shlobj.h>
constexpr wchar_t pageURL[]=L"https://nuomi.invalid/desktop.html";
ComPtr<ICoreWebView2Environment> pageEnvironment;
HRESULT servePage(ICoreWebView2* view){
 HRSRC resource=FindResourceW(nullptr,MAKEINTRESOURCEW(101),RT_RCDATA);
 if(!resource)return HRESULT_FROM_WIN32(ERROR_RESOURCE_DATA_NOT_FOUND);
 auto data=static_cast<const BYTE*>(LockResource(LoadResource(nullptr,resource)));
 auto size=SizeofResource(nullptr,resource);
 if(!data||!size)return E_FAIL;
 HRESULT hr=view->AddWebResourceRequestedFilter(pageURL,COREWEBVIEW2_WEB_RESOURCE_CONTEXT_DOCUMENT);
 if(FAILED(hr))return hr;
 EventRegistrationToken token{};
 return view->add_WebResourceRequested(Callback<ICoreWebView2WebResourceRequestedEventHandler>(
  [data,size](ICoreWebView2*,ICoreWebView2WebResourceRequestedEventArgs* args)->HRESULT{
   ComPtr<IStream> stream;stream.Attach(SHCreateMemStream(data,size));
   if(!stream)return E_OUTOFMEMORY;
   ComPtr<ICoreWebView2WebResourceResponse> response;
   HRESULT result=pageEnvironment->CreateWebResourceResponse(stream.Get(),200,L"OK",
    L"Content-Type: text/html; charset=utf-8\r\nCache-Control: no-store",&response);
   if(FAILED(result))return result;
   return args->put_Response(response.Get());
  }).Get(),&token);
}
bool preparePortable(){
 LPWSTR ver=nullptr;
 HRESULT hr=GetAvailableCoreWebView2BrowserVersionString(nullptr,&ver);
 CoTaskMemFree(ver);
 if(FAILED(hr)){
  MessageBoxW(nullptr,L"请安装 Microsoft Edge WebView2 运行时后重新启动糯米。\nhttps://developer.microsoft.com/microsoft-edge/webview2/",
    L"糯米 · 缺少运行时",MB_ICONINFORMATION);
  return false;
 }
 PWSTR local=nullptr;
 if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&local)))return false;
 auto folder=std::wstring(local)+L"\\NuomiCursor";CoTaskMemFree(local);
 if((!CreateDirectoryW(folder.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)||!SetCurrentDirectoryW(folder.c_str())){
  MessageBoxW(nullptr,L"请检查当前用户的本地应用数据目录是否可写。",L"糯米 · 启动失败",MB_ICONERROR);
  return false;
 }
 return true;
}
