local w,h,startW,startH,resize,previous,lastId
local function round(n) return math.floor(n+.5) end
local function limit(n,a,b) return math.min(b,math.max(a,round(n))) end
local function opt(m,k,v) SKIN:Bang('!SetOption',m,k,tostring(v)) end
local function box(m,x,y,a,b,font)
 opt(m,'X',round(x));opt(m,'Y',round(y))
 if a then opt(m,'W',round(a)) end
 if b then opt(m,'H',round(b)) end
 if font then opt(m,'FontSize',round(font)) end
end
local function shape(m,k,s,c)
 opt(m,k,s..' | StrokeWidth 0 | Fill Color '..c)
end
local function rect(x,y,a,b,r)
 return string.format('Rectangle %d,%d,%d,%d,%d',round(x),round(y),round(a),round(b),round(r))
end
local function save()
 SKIN:Bang('!WriteKeyValue','Variables','PanelW',tostring(w))
 SKIN:Bang('!WriteKeyValue','Variables','PanelH',tostring(h))
end
function Layout(width,height)
 local a=limit(width,280,820)
 local b=limit(height,132,math.min(700,a*1.55))
 if a==w and b==h then return end
 w,h=a,b
 local tall=h>=225 and w/h<1.55
 local scale=math.min(1.7,math.max(.88,math.min(w/320,h/(tall and 330 or 150))))
 local r=limit(scale*23,18,36)
 local pad=round(10*scale)
 local art=tall and math.min(w-2*pad,h-round(128*scale)) or math.min(h-2*pad,w-176*scale-pad)
 art=math.max(86,round(art))
 local ax=tall and 10+(w-art)/2 or 10+pad
 local ay=tall and 10+pad or 10+(h-art)/2
 local l=tall and 10+pad or ax+art+5
 local right=10+w-pad
 local cx=(l+right)/2
 local span=right-l
 local rad=limit(art*.10,10,24)
 box('Canvas',0,0,w+20,h+20)
 shape('Base','Shape',rect(9,11,w+2,h+2,r+1),'0,0,0,28')
 shape('Base','Shape2',rect(10,10,w,h,r),'30,30,30')
 shape('Record','Shape',rect(ax,ay,art,art,rad),'44,44,46')
 for i,v in ipairs({.44,.39,.34,.29,.24,.136,.026}) do
  local circle=string.format('Ellipse %d,%d,%d',round(ax+art/2),round(ay+art/2),round(v*art))
  if i>1 and i<6 then opt('Record','Shape'..(i+1),circle..' | Extend Ring')
  else shape('Record','Shape'..(i+1),circle,i==6 and '255,90,90' or '18,18,19') end
 end
 box('Mask',ax,ay)
 shape('Mask','Shape',rect(0,0,art,art,rad),'255,255,255')
 box('Art',0,0,art,art);box('Launch',ax,ay,art,art)
 local bottom=10+h
 local cy=bottom-round(32*scale)
 local sy=cy-round(32*scale)
 local top=tall and ay+art+2 or 10+math.max(4,(h-150*scale)/2)
 local textSpace=sy-top-9*scale
 local titleFont=limit(math.min(span/13,14*scale),10,24)
 box('Song',cx,top+textSpace*.20,span-3,24*scale,titleFont)
 box('Artist',cx,top+textSpace*.54,span-3,20*scale,11*scale)
 box('AlbumName',cx,top+textSpace*.84,span-3,18*scale,9.5*scale)
 local timeWidth=round(35*scale)
 local bar=round(span)-2*timeWidth
 local bx=round(cx-bar/2)
 box('Track',bx,sy-2,bar,4)
 box('Seek',bx,sy-10,bar,20)
 SKIN:Bang('!SetVariable','BarLength',tostring(bar))
 opt('Thumb','X','('..(bx-5)..'+'..bar..'*[mProgress:2]/100)')
 opt('Thumb','Y',sy-5)
 box('Time',bx-timeWidth/2,sy,timeWidth,18*scale,8*scale)
 box('Length',bx+bar+timeWidth/2,sy,timeWidth,18*scale,8*scale)
 local step=math.min(span/5.15,64*scale)
 local hit=math.floor(step)
 local z=math.min(1.7,step/32,scale)
 local bh=math.min(40*scale,step+4)
 for i,m in ipairs({'PrevHit','ToggleHit','NextHit'}) do
  box(m,cx+(i-2)*step-hit/2,cy-bh/2,hit,bh)
 end
 for _,m in ipairs({'Quotes','CloseWords'}) do box(m,cx-step*2.06,cy,step*1.12,bh,math.min(10*scale,step*.28)) end
 box('OpenApp',cx+step*2,cy,hit,bh,11*scale)
 for _,m in ipairs({'Back','Forward','Play','Pause'}) do
  local offset=(m=='Back' and -step) or (m=='Forward' and step) or 0
  local rx=offset==0 and 10 or 11
  local ry=offset==0 and 11 or 10
  box(m,cx+offset-rx,cy-ry)
  opt(m,'TransformationMatrix',string.format('%.3f;0;0;%.3f;%.3f;%.3f',z,z,(1-z)*(cx+offset),(1-z)*cy))
 end
 local mid=10+w/2
 local area=cy-bh/2-12
 local font=limit(math.min(w/24,area/8),10,23)
 box('Hint',mid,10+area*.12,w-28,14*scale,8*scale)
 box('Before',mid,10+area*.30,w-28,area*.18,math.max(9,font-2))
 box('Current',mid,10+area*.57,w-28,area*.36,font)
 box('After',mid,10+area*.86,w-28,area*.18,math.max(9,font-2))
 box('Scroll',20,12,w-20,area)
 box('Notice',mid,16,w-40,12,8)
 box('Grip',w-12,h-12)
 box('ResizeHit',w-18,h-15,25,23)
 SKIN:Bang('!UpdateMeter','*')
 SKIN:Bang('!Redraw')
end
function Reset()
 Layout(320,150)
 save()
end
function Initialize()
 resize=SKIN:GetMeasure('mResize')
end
function Update()
 if not w then Layout(tonumber(SKIN:GetVariable('PanelW')) or 320,tonumber(SKIN:GetVariable('PanelH')) or 150) end
 local data=resize:GetStringValue() or ''
 if data~=previous then
  previous=data
  local id,dx,dy,active=data:match('^(%d+) (%-?%d+) (%-?%d+) (%d)$')
  if id then
   if id~=lastId then startW,startH,lastId=w,h,id end
   Layout(startW+tonumber(dx),startH+tonumber(dy))
   if active=='0' then save() end
  end
 end
 return w
end
