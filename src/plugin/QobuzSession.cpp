#include <windows.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Media.Control.h>
#include <winrt/Windows.Storage.Streams.h>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <fstream>
#include <string>
#include <algorithm>
#include <cwctype>
using namespace winrt;
using namespace Windows::Media::Control;
using namespace Windows::Storage::Streams;
using namespace std;
using Manager=GlobalSystemMediaTransportControlsSessionManager;
using Session=GlobalSystemMediaTransportControlsSession;
using Status=GlobalSystemMediaTransportControlsSessionPlaybackStatus;
struct Track {
 wstring title=L"Open Qobuz",artist=L"Start a track to connect",album,cover,elapsed,total,state=L"READY";
 double progress=0,seconds=0;
 long long length=0;
 wstring before,lyric,after,hint,notice;
};
struct Field {wstring name,value;};
mutex guard;
condition_variable wake;
Track latest;
thread worker;
int refs=0;
bool stopping=false;
wstring action;
bool matches(wstring id){
 transform(id.begin(),id.end(),id.begin(),[](wchar_t c){return (wchar_t)towlower(c);});
 return id.find(L"qobuz")!=wstring::npos;
}
wstring clockText(long long n){
 return to_wstring(n/60)+L":"+(n%60<10?L"0":L"")+to_wstring(n%60);
}
wstring artwork(IRandomAccessStreamReference const &thumb,int slot){
 if(!thumb)return {};
 auto s=thumb.OpenReadAsync().get();
 auto size=s.Size();
 if(!size || size>12000000)return {};
 DataReader reader(s);
 if(reader.LoadAsync((uint32_t)size).get()!=size)return {};
 vector<uint8_t> bytes((size_t)size);
 reader.ReadBytes(bytes);
 wchar_t tmp[MAX_PATH+1]={};
 auto n=GetTempPathW(MAX_PATH,tmp);
 if(!n||n>=MAX_PATH)return {};
 wstring path=wstring(tmp)+L"QobuzRain-"+to_wstring(GetCurrentProcessId())+L"-"+to_wstring(slot)+L".jpg";
 ofstream file(path.c_str(),ios::binary);
 file.write((char*)bytes.data(),bytes.size()); file.close();
 return file?path:L"";
}
#include "LocalQueue.h"
#include "Lyrics.h"
bool sizing=false;
POINT origin{};
unsigned long serial=0;
bool dragging=false;
int dragX=0,dragWidth=202;
double dragValue=0;
double percent(int x){return clamp(100.*x/dragWidth,0.,100.);}
void run(){
#ifdef SAMPLE
 lock_guard sampleLock(guard);
 latest={L"Dark City, Dead Man",L"Cult of Luna",L"Somewhere Along the Highway",L"",L"6:07",L"15:47",L"PLAYING",38.75};
 return;
#endif
 try{
 init_apartment(apartment_type::multi_threaded);
 {
 Manager manager{nullptr};
 LocalQueue local;
 Lyrics lyrics;
 ULONGLONG until=0,started=0;
 wstring target,notice;
 double requested=0;
 long long original=0;
 wstring key,files[2],image;
 int slot=0;
 for(;;){
  wstring cmd;
  {unique_lock lock(guard);if(stopping)break;cmd.swap(action);}
  Track t;
  bool seeking=cmd.find(L"Seek ")==0;
  double fraction=seeking?clamp(_wtof(cmd.c_str()+5)/100.,0.,1.):0.;
  bool sent=false;
  try{
   if(!manager)manager=Manager::RequestAsync().get();
   Session q{nullptr};
   for(auto const& item:manager.GetSessions()){
    if(!matches(item.SourceAppUserModelId().c_str()))continue;
    q=item;
    if(q.GetPlaybackInfo().PlaybackStatus()==Status::Playing)break;
   }
   if(q){
    if(cmd==L"Toggle")q.TryTogglePlayPauseAsync().get();
    if(cmd==L"Next")q.TrySkipNextAsync().get();
    if(cmd==L"Previous")q.TrySkipPreviousAsync().get();
    auto meta=q.TryGetMediaPropertiesAsync().get();
    auto info=q.GetPlaybackInfo();
    bool playing=info.PlaybackStatus()==Status::Playing;
    t.state=playing?L"PLAYING":L"PAUSED";
    if(meta){
     t.title=meta.Title().c_str();t.artist=meta.Artist().c_str();t.album=meta.AlbumTitle().c_str();
     if(t.title.empty())t.title=L"Qobuz";
     auto id=t.title+L"\n"+t.artist+L"\n"+t.album;
     if(id!=key){key=id;image.clear();slot=1-slot;}
     if(image.empty() && meta.Thumbnail()){
      try{image=artwork(meta.Thumbnail(),slot);if(!image.empty())files[slot]=image;}catch(...){}
     }
     t.cover=image;
    }
    auto line=q.GetTimelineProperties();
    if(line){
     auto len=chrono::duration_cast<chrono::seconds>(line.EndTime()-line.StartTime()).count();
     auto pos=line.Position()-line.StartTime();
     auto delta=winrt::clock::now()-line.LastUpdatedTime();
     if(playing && delta.count()>0 && delta<chrono::hours(24))pos+=delta;
     if(len>0){
      if(seeking&&info.Controls().IsPlaybackPositionEnabled())sent=q.TryChangePlaybackPositionAsync(line.StartTime().count()+(long long)(fraction*len*10000000.)).get();
      t.length=len;t.seconds=pos.count()/10000000.;
      auto sec=clamp<long long>(chrono::duration_cast<chrono::seconds>(pos).count(),0,len);
      t.progress=100.0*sec/len;t.elapsed=clockText(sec);t.total=clockText(len);
     }
    }
   }else{key.clear();image.clear();}
  }catch(winrt::hresult_error const& e){
#ifdef TEST
 wprintf(L"%08x %s\n",(unsigned)e.code(),e.message().c_str());
#endif
 manager=nullptr;t.state=L"RETRYING";
 if(e.code()==E_ACCESSDENIED){t.state=L"NO ACCESS";t.artist=L"Windows denied media access";}
 }catch(...){manager=nullptr;t.state=L"RETRYING";}
  if(t.state!=L"PLAYING" && t.state!=L"PAUSED")local.read(t,cmd);
  auto now=GetTickCount64();
  if(seeking){
   if(!sent&&t.length>0){
    HWND player=nullptr;EnumWindows(findPlayer,(LPARAM)&player);
    sent=seekPlayer(player,fraction);
   }
   started=GetTickCount64();now=started;target=t.title;original=local.stamp;
   requested=t.length*fraction;
   notice=sent?L"":L"Open the full Qobuz player to seek";
   until=now+(sent?11500:3300);
  }
  if(now<until&&target==t.title){
   if(!notice.empty())t.notice=notice;
   else if(t.length>0 && ((local.stamp&&original==local.stamp)||now-started<700)){
    t.seconds=min<double>(t.length,requested+(t.state==L"PLAYING"?(now-started)/1000.:0.));
    t.elapsed=clockText((long long)t.seconds);t.progress=t.seconds*100/t.length;
   }
  }
  lyrics.update(t);
  unique_lock lock(guard);latest=t;
  wake.wait_for(lock,chrono::milliseconds(350),[]{return stopping||!action.empty();});
 }
 for(auto& f:files)if(!f.empty())DeleteFileW(f.c_str());
 }
 uninit_apartment();
 }catch(...){lock_guard lock(guard);latest.state=L"OFFLINE";}
}
#define API extern "C" __declspec(dllexport)
API void Initialize(void** data,void*){
 *data=new Field;
 if(++refs==1){stopping=false;sizing=false;lyricsOpen=false;dragging=false;action.clear();latest=Track{};worker=thread(run);}
}
API void Reload(void* data,void* rm,double* maximum){
 using Read=LPCWSTR(__cdecl*)(void*,LPCWSTR,LPCWSTR,BOOL);
 auto read=(Read)GetProcAddress(GetModuleHandleW(L"Rainmeter.dll"),"RmReadString");
 if(read)((Field*)data)->name=read(rm,L"Field",L"Title",TRUE);
 *maximum=100;
}
API double Update(void* data){
 auto& f=*(Field*)data;
 lock_guard lock(guard);
 auto& t=latest;
 if(f.name==L"Resize"){
  if(sizing){
   POINT now{};
   if(!GetCursorPos(&now))now=origin;
   sizing=(GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0;
   f.value=to_wstring(serial)+L" "+to_wstring(now.x-origin.x)+L" "+to_wstring(now.y-origin.y)+(sizing?L" 1":L" 0");
  }
  return sizing?1:0;
 }
 if(f.name==L"Progress"&&dragging){
  POINT pt{};GetCursorPos(&pt);dragValue=percent(pt.x-dragX);
  if(!(GetAsyncKeyState(VK_LBUTTON)&0x8000)){
   dragging=false;action=L"Seek "+to_wstring(dragValue);wake.notify_one();
  }
  f.value=to_wstring(dragValue);return dragValue;
 }
 if(f.name==L"Progress"){f.value=to_wstring(t.progress);return t.progress;}
 f.value=f.name==L"Before"?t.before:f.name==L"Lyric"?t.lyric:f.name==L"After"?t.after:f.name==L"Hint"?t.hint:f.name==L"Notice"?t.notice:
 f.name==L"Artist"?t.artist:f.name==L"Album"?t.album:f.name==L"Cover"?t.cover:
 f.name==L"State"?t.state:f.name==L"Elapsed"?(dragging?clockText((long long)(t.length*dragValue/100)):t.elapsed):f.name==L"Total"?t.total:t.title;
 return f.name==L"State"?(t.state==L"PLAYING"?1:0):t.progress;
}
API LPCWSTR GetString(void* data){return ((Field*)data)->value.c_str();}
API void ExecuteBang(void*,LPCWSTR cmd){lock_guard lock(guard);wstring c(cmd);
 if(c==L"Resize"){
  if(GetCursorPos(&origin)){++serial;sizing=true;}
  return;
 }
 if(c.find(L"Drag ")==0){
  POINT pt{};GetCursorPos(&pt);int x=_wtoi(cmd+5);
  auto split=c.find(L" ",5);
  dragWidth=split==wstring::npos?202:clamp(_wtoi(cmd+split+1),20,2000);
  dragX=pt.x-x;dragValue=percent(x);dragging=true;return;
 }
 if(c==L"LyricsOn"){lyricsOpen=true;return;}
 if(c==L"LyricsOff"){lyricsOpen=false;return;}
 if(c==L"Up"){--scrollLines;return;}
 if(c==L"Down"){++scrollLines;return;}
 action=c;wake.notify_one();}
API void Finalize(void* data){
 delete (Field*)data;
 if(--refs==0){
  {lock_guard lock(guard);stopping=true;wake.notify_one();}
  if(worker.joinable())worker.join();
 }
}
#ifdef TEST
#include <iostream>
int main(){
 if(coverPath(L"zuamk8fvbr4eb")!=L"/images/covers/eb/r4/zuamk8fvbr4eb_230.jpg")return 3;
 if(!matches(L"com.squirrel.Qobuz.Qobuz")||matches(L"Chrome")||clockText(367)!=L"6:07")return 2;
 Lines l;Track x;l.parse(L"[00:01.20]Alpha\n[00:04.54]Beta\n[00:07.00]Gamma",true);
 x.seconds=4.7;l.display(x);
 if(x.lyric!=L"Beta"||x.before!=L"Alpha"||x.after!=L"Gamma"||percent(101)!=50||percent(205)!=100||percent(-4)!=0)return 4;
 dragWidth=98;
 if(percent(49)!=50||percent(98)!=100||percent(0)!=0||percent(110)!=100)return 7;
 dragWidth=202;
 Lines plain;plain.parse(L"One\nTwo",false);scrollLines=1;plain.display(x);if(x.lyric!=L"Two")return 5;
 Field test;test.name=L"Progress";latest.progress=37.5;
 if(Update(&test)!=37.5||_wtof(GetString(&test))!=37.5)return 6;
 void* p;Initialize(&p,nullptr);Sleep(2400);Update(p);
 wcout<<latest.state<<L" "<<GetString(p)<<L" / "<<latest.artist<<L" / "<<latest.album<<L" / "<<latest.elapsed<<L" / "<<latest.total<<endl;Finalize(p);return latest.state==L"NO ACCESS"||latest.state==L"RETRYING"||latest.state==L"OFFLINE";
}
#endif








