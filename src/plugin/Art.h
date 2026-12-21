#include <winhttp.h>
#include <future>
#pragma comment(lib,"winhttp.lib")
struct Net {
 HINTERNET h;
 ~Net(){if(h)WinHttpCloseHandle(h);}
};
wstring coverPath(const wstring& id){
 if(id.size()<4 || id.size()>32 || id.find_first_not_of(L"0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ")!=wstring::npos)return {};
 return L"/images/covers/"+id.substr(id.size()-2)+L"/"+id.substr(id.size()-4,2)+L"/"+id+L"_230.jpg";
}
wstring downloadCover(wstring id){
 try{
  auto uri=coverPath(id);
  if(uri.empty())return {};
  auto dir=fs::temp_directory_path()/L"QobuzMidnightArt";
  fs::create_directories(dir);
  auto file=dir/(id+L".jpg");
  if(fs::exists(file)&&fs::file_size(file)>100)return file.wstring();
  Net session{WinHttpOpen(L"QobuzMidnight/1.2",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,nullptr,nullptr,0)};
  if(!session.h)return {};
  WinHttpSetTimeouts(session.h,2000,2500,2500,3000);
  Net server{WinHttpConnect(session.h,L"static.qobuz.com",443,0)};
  if(!server.h)return {};
  Net req{WinHttpOpenRequest(server.h,L"GET",uri.c_str(),nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE)};
  if(!req.h)return {};
  DWORD flags=WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_REDIRECTS;
  WinHttpSetOption(req.h,WINHTTP_OPTION_DISABLE_FEATURE,&flags,sizeof(flags));
  if(!WinHttpSendRequest(req.h,nullptr,0,nullptr,0,0,0)||!WinHttpReceiveResponse(req.h,nullptr))return {};
  DWORD code=0,size=sizeof(code);
  if(!WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&code,&size,nullptr)||code!=200)return {};
  string data; char block[16384]; DWORD got;
  while(data.size()<2000000){
   if(!WinHttpReadData(req.h,block,sizeof(block),&got))return {};
   if(!got)break;
   data.append(block,got);
  }
  if(data.size()<100||data.size()>=2000000||data.substr(0,2)!="\xff\xd8")return {};
  ofstream out(file,ios::binary);out.write(data.data(),data.size());out.close();
  if(out)return file.wstring();
 }catch(...){}
 return {};
}
struct ArtCache {
 future<wstring> job;
 wstring requested,path;
 chrono::steady_clock::time_point retry{};
 wstring get(const wstring& id){
  if(id.empty())return {};
  if(job.valid()){
   if(job.wait_for(chrono::seconds(0))!=future_status::ready)return {};
   path=job.get();
  }
  if(requested!=id || (path.empty()&&chrono::steady_clock::now()>retry)){
   requested=id;path.clear();retry=chrono::steady_clock::now()+chrono::seconds(45);
   job=async(launch::async,downloadCover,id);
  }
  return path;
 }
};
