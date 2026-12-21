#include <winrt/Windows.Data.Json.h>
#include <winsqlite/winsqlite3.h>
#include <filesystem>
#include <memory>
#pragma comment(lib,"winsqlite3.lib")
#pragma comment(lib,"user32.lib")
using namespace Windows::Data::Json;
namespace fs=std::filesystem;
BOOL CALLBACK findPlayer(HWND w, LPARAM target){
 wchar_t cls[128]={},exe[2048]={};DWORD pid=0,n=2048;
 GetClassNameW(w,cls,128);
 if(wcsncmp(cls,L"Chrome_WidgetWin",16)!=0 || !GetWindowTextLengthW(w))return TRUE;
 GetWindowThreadProcessId(w,&pid);
 auto h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
 if(!h)return TRUE;
 auto ok=QueryFullProcessImageNameW(h,0,exe,&n);
 CloseHandle(h);
 auto name=wcsrchr(exe,L'\\');
 if(!ok||!name||_wcsicmp(name+1,L"Qobuz.exe"))return TRUE;
 *reinterpret_cast<HWND*>(target)=w;
 return FALSE;
}
#include "Art.h"
#include "Seek.h"
struct LocalQueue {
 ArtCache art;
 wstring release;
 fs::path folder;
 fs::file_time_type modified{};
 long long stamp=0,ms=0,id=-1,duration=0;
 Track cached;
 LocalQueue(){
  wchar_t path[4096]={};
  auto size=GetEnvironmentVariableW(L"APPDATA",path,4096);
  if(size && size<4096)folder=fs::path(path)/L"Qobuz";
 }
 bool lookup(long long track){
  sqlite3* db=nullptr;
  auto path=(folder/L"qobuz.db").u8string();
  auto result=sqlite3_open_v2(path.c_str(),&db,SQLITE_OPEN_READONLY,nullptr);
  unique_ptr<sqlite3,decltype(&sqlite3_close)> closeDb(db,sqlite3_close);
  if(result!=SQLITE_OK)return false;
  for(auto sql:{"SELECT title,coalesce(nullif(track_artists_names,''),release_artists_names),release_name,duration,release_id FROM S_Track WHERE id=? LIMIT 1",
                "SELECT title,'Qobuz','',duration,album_id FROM L_Track WHERE track_id=? LIMIT 1"}){
   sqlite3_stmt* s=nullptr;
   if(sqlite3_prepare_v2(db,sql,-1,&s,nullptr)!=SQLITE_OK)continue;
   unique_ptr<sqlite3_stmt,decltype(&sqlite3_finalize)> finalize(s,sqlite3_finalize);
   sqlite3_bind_int64(s,1,track);
   if(sqlite3_step(s)!=SQLITE_ROW)continue;
   auto field=[&](int i)->wstring{
    auto text=(const wchar_t*)sqlite3_column_text16(s,i);
    return text?text:L"";
   };
   cached=Track{};cached.title=field(0);cached.artist=field(1);cached.album=field(2);
   release=field(4);duration=sqlite3_column_int64(s,3);id=track;
   return true;
  }
  return false;
 }
 void refresh(){
  if(folder.empty())return;
  auto file=folder/L"player-0.json";
  auto changed=fs::last_write_time(file);
  if(changed==modified)return;
  auto len=fs::file_size(file);
  if(!len||len>32000000)return;
  ifstream input(file,ios::binary);
  string bytes((size_t)len,0);
  if(!input.read(bytes.data(),len))return;
  auto root=JsonObject::Parse(to_hstring(bytes));
  auto pos=root.GetNamedObject(L"player").GetNamedObject(L"data").GetNamedObject(L"position");
  auto q=root.GetNamedObject(L"playqueue").GetNamedObject(L"data");
  auto items=q.GetNamedArray(L"items");
  auto index=(uint32_t)q.GetNamedNumber(L"currentIndex");
  if(q.GetNamedBoolean(L"shuffled",false)){
   auto order=q.GetNamedArray(L"shuffledItems");
   if(index<order.Size()){
    auto v=order.GetAt(index);
    if(v.ValueType()==JsonValueType::Object)items=order;
    else if(v.ValueType()==JsonValueType::Number)index=(uint32_t)v.GetNumber();
    else if(v.ValueType()==JsonValueType::String){
     for(uint32_t i=0;i<items.Size();++i)if(items.GetObjectAt(i).GetNamedString(L"queueItemId")==v.GetString()){index=i;break;}
    }
   }
  }
  if(index>=items.Size()){stamp=0;return;}
  auto track=(long long)items.GetObjectAt(index).GetNamedNumber(L"trackId");
  if(track!=id&&!lookup(track)){
   release.clear();id=-1;duration=0;cached=Track{};cached.title=L"Track "+to_wstring(track);
   cached.artist=L"Metadata unavailable locally";
  }
  stamp=(long long)pos.GetNamedNumber(L"timestamp");
  ms=(long long)pos.GetNamedNumber(L"value");
  modified=changed;
 }
 void read(Track& t,const wstring& cmd){
  HWND window=nullptr;
  EnumWindows(findPlayer,(LPARAM)&window);
  if(cmd==L"Next"||cmd==L"Previous"||cmd==L"Toggle"){
   EnumWindows(findPlayer,(LPARAM)&window);
   if(window){
    int vk=cmd==L"Next"?VK_MEDIA_NEXT_TRACK:cmd==L"Previous"?VK_MEDIA_PREV_TRACK:VK_MEDIA_PLAY_PAUSE;
    INPUT keys[2]={};
    for(auto& key:keys){key.type=INPUT_KEYBOARD;key.ki.wVk=(WORD)vk;key.ki.dwFlags=KEYEVENTF_EXTENDEDKEY;}
    keys[1].ki.dwFlags|=KEYEVENTF_KEYUP;
    SendInput(2,keys,sizeof(INPUT));
   }
  }
  try{refresh();}catch(...){}
  if(!stamp)return;
  auto now=chrono::duration_cast<chrono::milliseconds>(chrono::system_clock::now().time_since_epoch()).count();
  auto age=max<long long>(0,now-stamp);
  if(age>16000){
   EnumWindows(findPlayer,(LPARAM)&window);
   if(!window && age>60000)return;
  }
  t=cached;
  t.cover=art.get(release);
  bool playing=age<=16000;
  if(window){
   wchar_t caption[1024]={};GetWindowTextW(window,caption,1024);
   if(!_wcsicmp(caption,L"Qobuz"))playing=false;
   else if(wcsstr(caption,L" - "))playing=true;
  }
  t.state=playing?L"PLAYING":L"PAUSED";
  t.length=duration;
  t.seconds=(ms+(playing?age:0))/1000.;
  auto sec=(long long)t.seconds;
  if(duration>0){
   sec=clamp<long long>(sec,0,duration);
   t.total=clockText(duration);t.progress=clamp(100.0*t.seconds/duration,0.,100.);
  }
  t.elapsed=clockText(sec);
 }
};


