#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <string>
#include <vector>
#define CALLBACK
using BOOL=int;using LONG=long;using DWORD=unsigned;using UINT=unsigned;using LPARAM=intptr_t;using LRESULT=intptr_t;using WPARAM=uintptr_t;using ULONGLONG=uint64_t;using UINT_PTR=uintptr_t;using DWORD_PTR=uintptr_t;using COLORREF=unsigned;using HDC=void*;using HFONT=void*;using HGDIOBJ=void*;using HPEN=void*;using HTHEME=void*;using HRESULT=int;
constexpr int FALSE=0,TRUE=1,MAX_PATH=260,LOGPIXELSX=88,TRANSPARENT=1,FW_NORMAL=400,DEFAULT_CHARSET=1,OUT_TT_ONLY_PRECIS=7,CLIP_DEFAULT_PRECIS=0,DEFAULT_QUALITY=0,DEFAULT_PITCH=0,FF_DONTCARE=0,DT_CENTER=1,DT_VCENTER=4,DT_SINGLELINE=0x20,PS_SOLID=0;
constexpr HRESULT S_OK=0,E_FAIL=-1;
#define SUCCEEDED(hr) ((hr)>=0)
#define FAILED(hr) ((hr)<0)
constexpr COLORREF CLR_INVALID=0xffffffffu;
#define RGB(r,g,b) ((COLORREF)(((r)&0xffu)|(((g)&0xffu)<<8)|(((b)&0xffu)<<16)))
#define GetRValue(c) ((c)&0xffu)
#define GetGValue(c) (((c)>>8)&0xffu)
#define GetBValue(c) (((c)>>16)&0xffu)
#define MAKELONG(a,b) ((static_cast<unsigned>(a)&0xffffu)|((static_cast<unsigned>(b)&0xffffu)<<16))
constexpr UINT TB_BUTTONCOUNT=1,TB_GETBUTTON=2,TB_GETSTATE=3,TB_HIDEBUTTON=4,TB_AUTOSIZE=5,TB_MOVEBUTTON=6,TB_GETMAXSIZE=7,TB_GETRECT=8,TB_COMMANDTOINDEX=9,TB_GETHOTITEM=15;
constexpr UINT RB_GETBANDCOUNT=10,RB_GETBANDINFOW=11,RB_SETBANDINFOW=12,RB_SHOWBAND=13;
constexpr UINT RBBIM_CHILD=1,RBBIM_CHILDSIZE=2,RBBIM_SIZE=4,SWP_NOSIZE=1,SWP_NOMOVE=2,SWP_NOZORDER=4,SWP_NOACTIVATE=16,WM_WINDOWPOSCHANGING=0x46,WM_NCDESTROY=0x82,WM_PAINT=0x0f;
constexpr unsigned char TBSTATE_PRESSED=2,TBSTATE_ENABLED=4,TBSTATE_HIDDEN=8,BTNS_SEP=1,BTNS_WHOLEDROPDOWN=0x80;
constexpr DWORD HideBack=512,HideForward=1024,HideHistory=2048,TravelReorder=4096;
constexpr const wchar_t *TOOLBARCLASSNAMEW=L"ToolbarWindow32";
struct RECT{int left{},top{},right{},bottom{};};
struct SIZE{int cx{},cy{};};
struct WINDOWPOS{void*hwnd{};void*hwndInsertAfter{};int x{},y{},cx{},cy{};UINT flags{};};
struct TBBUTTON {int iBitmap{},idCommand{};unsigned char fsState{},fsStyle{};};
struct Window;using HWND=Window*;
using Subclass=LRESULT(*)(HWND,UINT,WPARAM,LPARAM,UINT_PTR,DWORD_PTR);
struct REBARBANDINFOW{UINT cbSize{},fMask{},fStyle{};HWND hwndChild{};UINT cxMinChild{},cyMinChild{},cx{};};
struct Band{HWND child;UINT cx{},cxMin{},cyMin{};bool visible=true;};
struct Window {std::wstring name;Window*parent=nullptr;std::vector<Window*>children;std::vector<Band>bands;std::vector<TBBUTTON>buttons;bool live=true;unsigned pid=42,thread=7;int calls=0,autosize=0,width=100,height=34;Subclass subclass{};UINT_PTR subId{};DWORD_PTR subData{};};
bool IsWindow(HWND h){return h&&h->live;}
ULONGLONG now=100;bool failMove=false;int moveCalls=0;LONG locks=0;
LONG InterlockedIncrement(LONG*p){return ++*p;}
LONG InterlockedDecrement(LONG*p){return --*p;}
ULONGLONG GetTickCount64(){return now;}
bool IsClass(HWND h,const wchar_t *name){return IsWindow(h)&&h->name==name;}
HWND GetParent(HWND h){return h?h->parent:nullptr;}
DWORD GetCurrentProcessId(){return 42;}DWORD GetCurrentThreadId(){return 7;}
DWORD GetWindowThreadProcessId(HWND h,DWORD *pid){if(!h)return 0;*pid=h->pid;return h->thread;}
HWND FindWindowExW(HWND p,HWND,const wchar_t *name,const wchar_t*){if(p)for(auto h:p->children)if(IsWindow(h)&&h->name==name)return h;return nullptr;}
BOOL GetWindowRect(HWND h,RECT *r){if(!IsWindow(h)||!r)return FALSE;r->left=0;r->top=0;r->right=h->width;r->bottom=h->height;return TRUE;}
BOOL SetWindowPos(HWND h,void*,int,int,int cx,int cy,UINT){if(!IsWindow(h))return FALSE;h->width=cx;h->height=cy;return TRUE;}
BOOL SetWindowSubclass(HWND h,Subclass f,UINT_PTR id,DWORD_PTR d){if(!IsWindow(h))return FALSE;h->subclass=f;h->subId=id;h->subData=d;return TRUE;}
BOOL RemoveWindowSubclass(HWND h,Subclass f,UINT_PTR id){if(h&&h->subclass==f&&h->subId==id){h->subclass=nullptr;h->subData=0;return TRUE;}return FALSE;}
LRESULT DefSubclassProc(HWND,UINT,WPARAM,LPARAM){return 0;}
int historyGlyphDraws=0;RECT lastHistoryRect{};
BOOL GetUpdateRect(HWND,RECT*r,BOOL){if(r)*r={0,0,26,32};return TRUE;}
HDC GetDC(HWND){return reinterpret_cast<HDC>(1);}
int ReleaseDC(HWND,HDC){return 1;}
int GetDeviceCaps(HDC,int){return 96;}
COLORREF GetPixel(HDC,int,int){return RGB(255,255,255);}
HFONT CreateFontW(int,int,int,int,int,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,const wchar_t*){return reinterpret_cast<HFONT>(1);}
HGDIOBJ SelectObject(HDC,HGDIOBJ o){return o;}
int SetBkMode(HDC,int m){return m;}
COLORREF SetTextColor(HDC,COLORREF c){return c;}
int DrawTextW(HDC,const wchar_t*,int,RECT*r,UINT){++historyGlyphDraws;lastHistoryRect=*r;return 1;}
BOOL DeleteObject(HGDIOBJ){return TRUE;}
HPEN CreatePen(int,int,COLORREF){return reinterpret_cast<HPEN>(1);}
BOOL MoveToEx(HDC,int,int,void*){return TRUE;}
BOOL LineTo(HDC,int,int){return TRUE;}
std::wstring mockThemePath=L"C:\\Windows\\Resources\\Themes\\aero\\aero.msstyles";
int navThemeDraws=0,lastNavPart=0,lastNavState=0;int mockHotItem=-1;
HRESULT GetCurrentThemeName(wchar_t*out,int max,wchar_t*,int,wchar_t*,int){if(mockThemePath.empty())return E_FAIL;wcsncpy(out,mockThemePath.c_str(),max);out[max-1]=0;return S_OK;}
HTHEME OpenThemeData(HWND,const wchar_t*){return reinterpret_cast<HTHEME>(1);}
BOOL IsThemePartDefined(HTHEME,int,int){return TRUE;}
HRESULT DrawThemeBackground(HTHEME,HDC,int p,int st,const RECT*,const RECT*){++navThemeDraws;lastNavPart=p;lastNavState=st;return S_OK;}
HRESULT CloseThemeData(HTHEME){return S_OK;}
LRESULT SendMessageW(HWND h,UINT msg,WPARAM w,LPARAM l){
 if(!IsWindow(h))return 0;
 if(msg==RB_GETBANDCOUNT)return h->bands.size();
 if(msg==RB_GETBANDINFOW){if(w>=h->bands.size())return 0;auto p=reinterpret_cast<REBARBANDINFOW*>(l);p->hwndChild=h->bands[w].child;p->cx=h->bands[w].cx;p->cxMinChild=h->bands[w].cxMin;p->cyMinChild=h->bands[w].cyMin;return 1;}
 if(msg==RB_SETBANDINFOW){if(w>=h->bands.size())return 0;auto p=reinterpret_cast<REBARBANDINFOW*>(l);if(p->fMask&RBBIM_SIZE)h->bands[w].cx=p->cx;if(p->fMask&RBBIM_CHILDSIZE){h->bands[w].cxMin=p->cxMinChild;h->bands[w].cyMin=p->cyMinChild;}return 1;}
 if(msg==RB_SHOWBAND){if(w>=h->bands.size())return 0;h->bands[w].visible=(l!=0);return 1;}
 if(msg==TB_BUTTONCOUNT)return h->buttons.size();
 if(msg==TB_GETBUTTON){if(w>=h->buttons.size())return 0;*reinterpret_cast<TBBUTTON*>(l)=h->buttons[w];return 1;}
 if(msg==TB_MOVEBUTTON){++moveCalls;if(failMove||w>=h->buttons.size()||l<0||static_cast<size_t>(l)>=h->buttons.size())return 0;auto item=h->buttons[w];h->buttons.erase(h->buttons.begin()+w);h->buttons.insert(h->buttons.begin()+l,item);return 1;}
 if(msg==TB_AUTOSIZE){++h->autosize;return 0;}
 if(msg==TB_GETMAXSIZE){auto s=reinterpret_cast<SIZE*>(l);int cx=0;for(auto &b:h->buttons)if(!(b.fsState&TBSTATE_HIDDEN))cx+=(b.idCommand==258?26:35);s->cx=cx;s->cy=32;return 1;}
 if(msg==TB_GETRECT){int x=0;for(auto &b:h->buttons){if(b.fsState&TBSTATE_HIDDEN)continue;int bw=(b.idCommand==258?26:35);if(b.idCommand==static_cast<int>(w)){*reinterpret_cast<RECT*>(l)={x,0,x+bw,32};return 1;}x+=bw;}return 0;}
 if(msg==TB_COMMANDTOINDEX){for(size_t i=0;i<h->buttons.size();++i)if(h->buttons[i].idCommand==static_cast<int>(w))return static_cast<LRESULT>(i);return -1;}
 if(msg==TB_GETHOTITEM)return mockHotItem;
 for(auto &button:h->buttons)if(button.idCommand==static_cast<int>(w)){
   if(msg==TB_GETSTATE)return button.fsState;
   if(msg==TB_HIDEBUTTON){++h->calls;if(l&0xffff)button.fsState|=TBSTATE_HIDDEN;else button.fsState&=~TBSTATE_HIDDEN;return 1;}
 }
 return msg==TB_GETSTATE?-1:0;
}
#include "ClassicTravelControlsImpl.inc"
static void Attach(Window &r,Window &t,Window &b){r.name=L"ReBarWindow32";t.name=L"TravelBand";b.name=TOOLBARCLASSNAMEW;t.parent=&r;b.parent=&t;t.width=100;t.height=34;b.width=96;b.height=32;r.bands={{&t,96,96,34,true}};r.children={&t};t.children={&b};b.buttons={{0,256,0,0},{1,257,0,0},{2,258,0,BTNS_WHOLEDROPDOWN}};}
static bool Hidden(const Window &w,int i){return (w.buttons[i].fsState&TBSTATE_HIDDEN)!=0;}
int main(){
 using namespace TharaNav;
 Window r,t,b;Attach(r,t,b);ClassicTravelControls control;
 assert(control.Apply(&r,0)==0&&b.calls==0);
 assert(control.Apply(&r,HideBack)==HideBack&&Hidden(b,0)&&!Hidden(b,1)&&!Hidden(b,2));
 int before=b.calls;assert(control.Apply(&r,HideBack)==HideBack&&b.calls==before);
 assert(control.Apply(&r,HideBack|HideForward|HideHistory)==(HideBack|HideForward|HideHistory));
 assert(Hidden(b,0)&&Hidden(b,1)&&Hidden(b,2)&&!r.bands[0].visible);
 assert(control.Apply(&r,HideHistory)==HideHistory&&!Hidden(b,0)&&!Hidden(b,1)&&Hidden(b,2));
 assert(r.bands[0].visible&&b.width==70&&t.width==74&&r.bands[0].cx==74&&r.bands[0].cxMin==74&&b.subclass!=nullptr);
 WINDOWPOS wp{&b,nullptr,0,0,96,32,0};b.subclass(&b,WM_WINDOWPOSCHANGING,0,reinterpret_cast<LPARAM>(&wp),b.subId,b.subData);
 assert(wp.cx==70);
 assert(control.Apply(&r,HideForward)==HideForward&&!Hidden(b,0)&&Hidden(b,1)&&!Hidden(b,2));
 assert(b.width==61&&t.width==65&&r.bands[0].cx==65&&r.bands[0].cxMin==65&&b.subclass!=nullptr);
 assert(control.Apply(&r,HideBack|HideForward)==(HideBack|HideForward)&&Hidden(b,0)&&Hidden(b,1)&&!Hidden(b,2));
 assert(b.width==26&&t.width==30&&r.bands[0].cx==30&&r.bands[0].cxMin==30&&b.subclass!=nullptr);
 historyGlyphDraws=0;b.subclass(&b,WM_PAINT,0,0,b.subId,b.subData);
 assert(historyGlyphDraws==1&&lastHistoryRect.left==0&&lastHistoryRect.right==26);
 // Custom .msstyles theme renders Navigation part 3 states instead of falling back to the generic chevron.
 mockThemePath=L"C:\\Windows\\Resources\\Themes\\custom\\gruvbox.msstyles";
 navThemeDraws=0;b.buttons[2].fsState=TBSTATE_ENABLED;mockHotItem=2;
 b.subclass(&b,WM_PAINT,0,0,b.subId,b.subData);
 assert(navThemeDraws==1&&lastNavPart==3&&lastNavState==2&&historyGlyphDraws==1);
 mockHotItem=-1;b.buttons[2].fsState=0;
 b.subclass(&b,WM_PAINT,0,0,b.subId,b.subData);
 assert(navThemeDraws==2&&lastNavPart==3&&lastNavState==4);
 mockThemePath=L"C:\\Windows\\Resources\\Themes\\aero\\aero.msstyles";
 assert(control.Apply(&r,0)==0&&b.width==96&&t.width==100&&r.bands[0].cx==96&&r.bands[0].cxMin==96&&b.subclass==nullptr);
 b.buttons[1].fsState |= TBSTATE_HIDDEN; // Test Explorer making a hidden button visible again:
 b.buttons[1].fsState &= ~TBSTATE_HIDDEN; // Explorer made the button visible again.
 assert(control.Apply(&r,HideForward)==HideForward&&Hidden(b,1));
 assert(control.Restore()&&!Hidden(b,1)&&control.changed==0);
 assert(control.Apply(&r,TravelReorder,0x020001u)==TravelReorder);
 assert(b.buttons[0].idCommand==257&&b.buttons[1].idCommand==256&&b.buttons[2].idCommand==258);
 assert(control.Apply(&r,TravelReorder|HideBack,0x020001u)==(TravelReorder|HideBack));
 assert(Hidden(b,1)&&!Hidden(b,0));
 assert(control.Restore()&&!Hidden(b,0)&&b.buttons[0].idCommand==256&&b.buttons[1].idCommand==257);
 assert(control.Apply(&r,TravelReorder,0)==0&&b.buttons[0].idCommand==256);
 failMove=true;int attempts=moveCalls;assert(control.Apply(&r,TravelReorder,0x020001u)==0&&moveCalls==attempts+1);
 assert(control.Apply(&r,TravelReorder,0x020001u)==0&&moveCalls==attempts+1); // bounded retry
 now+=2000;failMove=false;assert(control.Apply(&r,TravelReorder,0x020001u)==TravelReorder);
 assert(control.Restore()&&b.buttons[0].idCommand==256);
 b.buttons[0].fsState |= TBSTATE_HIDDEN; // Preserve a button hidden before this extension.
 assert(control.Apply(&r,HideBack)==HideBack&&control.changed==0);
 assert(control.Apply(&r,0)==0&&Hidden(b,0));
 assert(control.Restore()&&Hidden(b,0));
 b.buttons[0].fsState &= ~TBSTATE_HIDDEN;
 b.buttons[2].fsStyle=0;before=b.calls;
 assert(control.Apply(&r,HideBack|HideHistory)==0&&b.calls==before&&!Hidden(b,0));
 b.buttons[2].fsStyle=BTNS_WHOLEDROPDOWN;b.buttons[1].idCommand=999;
 assert(control.Apply(&r,HideBack)==0&&b.calls==before&&!Hidden(b,0));
 b.buttons[1].idCommand=257;b.buttons.push_back({3,259,0,0});
 assert(control.Apply(&r,HideBack)==0&&b.calls==before&&!Hidden(b,0));b.buttons.pop_back();
 b.pid=99;assert(control.Apply(&r,HideBack)==0&&b.calls==before);b.pid=42;
 Window r2,t2,b2;Attach(r2,t2,b2);assert(control.Apply(&r,HideBack)==HideBack&&Hidden(b,0));
 assert(control.Apply(&r2,HideHistory)==HideHistory&&!Hidden(b,0)&&Hidden(b2,2));
 assert(control.Restore()&&!Hidden(b2,2));
 assert(control.Apply(&r2,HideForward)==HideForward&&Hidden(b2,1));b2.live=false;
 assert(control.Restore()&&control.changed==0);
 puts("PASS original Back, Forward and History visibility, restoration, signature validation and recreation");
}
