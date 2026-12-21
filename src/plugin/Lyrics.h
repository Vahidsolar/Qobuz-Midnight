#include <sstream>
#include <atomic>
#include <cmath>
atomic<bool> lyricsOpen{false};
atomic<int> scrollLines{0};
wstring encodeField(wstring s){
 wstring r;const wchar_t* hex=L"0123456789ABCDEF";
 for(unsigned char c:to_string(hstring(s))){
  if(isalnum(c)||c=='-'||c=='_'||c=='.'||c=='~')r+=c;
  else{r+=L'%';r+=hex[c>>4];r+=hex[c&15];}
 }
 return r;
}
struct Lines {
 vector<pair<double,wstring>> rows;
 wstring msg=L"No lyrics found";
 bool synced=false;
 void parse(wstring data,bool timed){
  wistringstream stream(data);wstring s;
  while(getline(stream,s)){
   if(!s.empty()&&s.back()==L'\r')s.pop_back();
   if(!timed){if(!s.empty())rows.emplace_back(0,s);continue;}
   vector<double> tags;
   while(!s.empty()&&s.front()==L'['){
    auto end=s.find(L']');if(end==wstring::npos)break;
    int m;double sec;
    if(swscanf_s(s.c_str(),L"[%d:%lf",&m,&sec)==2)tags.push_back(m*60+sec);
    s.erase(0,end+1);
   }
   s.erase(0,s.find_first_not_of(L" \t"));
   for(double t:tags)rows.emplace_back(t,s.empty()?L"♪":s);
  }
  if(timed&&!rows.empty()){synced=true;stable_sort(rows.begin(),rows.end(),[](auto& a,auto& b){return a.first<b.first;});}
 }
 void display(Track& t){
  if(rows.empty()){t.lyric=msg;return;}
  int i=0;
  if(synced){
   if(t.seconds<rows[0].first)i=-1;
   while(i+1<(int)rows.size()&&rows[i+1].first<=t.seconds)++i;
  }else{
   i=clamp(scrollLines.load(),0,(int)rows.size()-1);scrollLines=i;
  }
  t.hint=synced?L"SYNCED  ·  LRCLIB":L"SCROLL  ·  LRCLIB";
  if(i>0)t.before=rows[i-1].second;
  t.lyric=i<0?L"♪":rows[i].second;
  if(i+1<(int)rows.size())t.after=rows[i+1].second;
 }
};
Lines requestLyrics(Track t){
 Lines r;
 try{
 init_apartment(apartment_type::multi_threaded);
 struct End{~End(){uninit_apartment();}}end;
 auto uri=L"/api/get?artist_name="+encodeField(t.artist)+L"&track_name="+encodeField(t.title)+L"&album_name="+encodeField(t.album)+L"&duration="+to_wstring(t.length);
 r.msg=L"Lyrics service unavailable";
 Net session{WinHttpOpen(L"QobuzMidnightRainmeter/1.3",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,nullptr,nullptr,0)};
 if(!session.h)return r;
 WinHttpSetTimeouts(session.h,2500,3000,3000,7000);
 Net server{WinHttpConnect(session.h,L"lrclib.net",443,0)};
 if(!server.h)return r;
 Net req{WinHttpOpenRequest(server.h,L"GET",uri.c_str(),nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE)};
 if(!req.h)return r;
 DWORD flags=WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_REDIRECTS;
 WinHttpSetOption(req.h,WINHTTP_OPTION_DISABLE_FEATURE,&flags,sizeof(flags));
 if(!WinHttpSendRequest(req.h,nullptr,0,nullptr,0,0,0)||!WinHttpReceiveResponse(req.h,nullptr))return r;
 DWORD status=0,size=sizeof(status);
 if(!WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&size,nullptr))return r;
 if(status==404){r.msg=L"No lyrics found";return r;}
 if(status!=200)return r;
 string bytes;char b[8192];DWORD n;
 while(bytes.size()<1000000){
  if(!WinHttpReadData(req.h,b,sizeof(b),&n))return r;
  if(!n)break;
  bytes.append(b,n);
 }
 auto json=JsonObject::Parse(to_hstring(bytes));
 r.msg=json.GetNamedBoolean(L"instrumental",false)?L"Instrumental":L"No lyrics found";
 auto field=[&](const wchar_t* name)->wstring{
  if(!json.HasKey(name)||json.GetNamedValue(name).ValueType()!=JsonValueType::String)return {};
  return json.GetNamedString(name).c_str();
 };
 r.parse(field(L"syncedLyrics"),true);
 if(r.rows.empty())r.parse(field(L"plainLyrics"),false);
 }catch(...){r.msg=L"Lyrics service unavailable";}
 return r;
}
struct Lyrics {
 wstring key;future<Lines> job;Lines lines;
 void update(Track& t){
  if(!lyricsOpen)return;
  if(t.artist.empty()||t.title==L"Open Qobuz"){t.lyric=L"Start a track in Qobuz";return;}
  auto id=t.artist+L"\n"+t.title+L"\n"+t.album;
  if(job.valid()){
   if(job.wait_for(chrono::seconds(0))!=future_status::ready){t.lyric=L"Looking up lyrics…";return;}
   lines=job.get();
  }
  if(id!=key){
   key=id;scrollLines=0;job=async(launch::async,requestLyrics,t);
   t.lyric=L"Looking up lyrics…";return;
  }
  lines.display(t);
 }
};
