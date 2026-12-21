bool seekPlayer(HWND window,double fraction){
 if(!window||!IsWindowVisible(window))return false;
 if(IsIconic(window)){
  ShowWindowAsync(window,SW_RESTORE);
  for(int i=0;i<15&&IsIconic(window);++i)Sleep(40);
  if(IsIconic(window))return false;
  Sleep(180);
 }
 auto old=SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 struct Restore{DPI_AWARENESS_CONTEXT ctx;~Restore(){if(ctx)SetThreadDpiAwarenessContext(ctx);}} restore{old};
 auto scale=GetDpiForWindow(window)/96.0;
 RECT bounds{};GetClientRect(window,&bounds);
 if(bounds.right<700*scale||bounds.bottom<360*scale)return false;
 POINT p{(LONG)clamp(fraction*bounds.right,2.,bounds.right-3.),bounds.bottom-(LONG)round(73.5*scale)};
 HWND child=ChildWindowFromPointEx(window,p,CWP_SKIPINVISIBLE|CWP_SKIPDISABLED|CWP_SKIPTRANSPARENT);
 if(!child)child=window;
 if(child!=window){
  wchar_t kind[100]={};GetClassNameW(child,kind,100);
  if(wcscmp(kind,L"Chrome_RenderWidgetHostHWND")!=0)return false;
  MapWindowPoints(window,child,&p,1);
  RECT client{};GetClientRect(child,&client);
  if(!PtInRect(&client,p)||client.right<bounds.right*0.9)return false;
 }
 LPARAM loc=MAKELPARAM(p.x,p.y);
 PostMessageW(child,WM_MOUSEMOVE,0,loc);
 bool down=PostMessageW(child,WM_LBUTTONDOWN,MK_LBUTTON,loc);
 bool up=PostMessageW(child,WM_LBUTTONUP,0,loc);
 return down&&up;
}

