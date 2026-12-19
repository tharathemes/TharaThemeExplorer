#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
#include "ToolbarPalette.h"
#define CALLBACK
#define FALSE 0
#define TRUE 1
using BYTE=uint8_t;using WORD=uint16_t;using LONG=int;using BOOL=int;using UINT=unsigned;using DWORD=unsigned;using COLORREF=unsigned;using ULONGLONG=uint64_t;using UINT_PTR=uintptr_t;using DWORD_PTR=uintptr_t;using WPARAM=uintptr_t;using LPARAM=intptr_t;using LRESULT=intptr_t;using INT_PTR=intptr_t;using HFONT=void*;using HANDLE=void*;using HDC=void*;
struct Bitmap{int w{},h{};std::vector<DWORD> pixels;};using HBITMAP=Bitmap*;
struct Icon{Bitmap*color{};std::vector<DWORD> pixels;};using HICON=Icon*;
struct ICONINFO{int fIcon{};HBITMAP hbmColor{},hbmMask{};};
struct BITMAP{int bmWidth{},bmHeight{};};
struct BITMAPINFOHEADER{DWORD biSize{};int biWidth{},biHeight{};WORD biPlanes{},biBitCount{};DWORD biCompression{};};
struct BITMAPINFO{BITMAPINFOHEADER bmiHeader{};};
constexpr int BI_RGB=0,DIB_RGB_COLORS=0;
#define GetRValue(c) ((c)&0xffu)
#define GetGValue(c) (((c)>>8)&0xffu)
#define GetBValue(c) (((c)>>16)&0xffu)
struct Window;struct Images;using HWND=Window*;using HIMAGELIST=Images*;
using Proc=LRESULT(*)(HWND,UINT,WPARAM,LPARAM,UINT_PTR,DWORD_PTR);
constexpr int WM_NCDESTROY=0x82,WM_COMMAND=0x111,WM_NOTIFY=0x4e,WM_GETFONT=0x31,WM_SETFONT=0x30,WM_CLIPBOARDUPDATE=0x31d,WM_WINDOWPOSCHANGING=0x46,WM_SIZE=0x05,WM_WINDOWPOSCHANGED=0x47,WM_SHOWWINDOW=0x18;
constexpr UINT SWP_NOMOVE=2,SWP_SHOWWINDOW=0x40,SWP_HIDEWINDOW=0x80,SIZE_RESTORED=0;
struct WINDOWPOS{HWND hwnd{},hwndInsertAfter{};int x{},y{},cx{},cy{};UINT flags{};};
constexpr int NM_CUSTOMDRAW=-12,CDDS_PREPAINT=1,CDDS_ITEMPREPAINT=0x10001,CDRF_NOTIFYITEMDRAW=0x20,CDRF_SKIPDEFAULT=4,CDIS_SELECTED=1,CDIS_HOT=0x40,CDIS_DISABLED=4,TB_GETSTATE=24,TBSTATE_PRESSED=2,TB_ENABLEBUTTON=26,TB_HIDEBUTTON=30;
struct RECT{int left{},top{},right{},bottom{};};
struct NMHDR{HWND hwndFrom{};UINT_PTR idFrom{};UINT code{};};
struct NMCUSTOMDRAW{NMHDR hdr{};DWORD dwDrawStage{};void*hdc{};RECT rc{};DWORD_PTR dwItemSpec{};UINT uItemState{};LPARAM lItemlParam{};};
constexpr int WM_THEMECHANGED=0x31a,WM_SYSCOLORCHANGE=0x15,WM_SETTINGCHANGE=0x1a,WM_DPICHANGED=0x2e0;
constexpr int TB_BUTTONSTRUCTSIZE=1,TB_SETEXTENDEDSTYLE=2,TB_ADDSTRINGW=3,TB_ADDBUTTONSW=4,TB_AUTOSIZE=5,TB_GETMAXSIZE=6,TB_GETIDEALSIZE=31,TB_SETIMAGELIST=7,TB_BUTTONCOUNT=8,TB_GETBUTTON=9;
constexpr int TB_GETIMAGELIST=20,TB_GETBUTTONSIZE=21,TB_SETMAXTEXTROWS=22,TB_SETBUTTONSIZE=23,TB_SETMETRICS=25,TB_GETHOTIMAGELIST=27,TB_GETPRESSEDIMAGELIST=28,TB_GETDISABLEDIMAGELIST=29,TB_SETSTATE=32,TB_INSERTBUTTONW=33;
constexpr int TP_BUTTON=1,TS_NORMAL=1,TS_HOT=2,TS_PRESSED=3,TS_DISABLED=4,TMT_TEXTCOLOR=3803;using HTHEME=void*;using HRESULT=int;
#define S_OK 0
#define E_FAIL (-1)
#define SUCCEEDED(hr) ((hr)>=0)
constexpr COLORREF CLR_INVALID=0xffffffffu;
constexpr int RB_IDTOINDEX=10,RB_GETBANDCOUNT=11,RB_GETBANDINFOW=12,RB_INSERTBANDW=13,RB_DELETEBAND=14,RB_SETBANDINFOW=15,RB_SHOWBAND=16;
constexpr UINT RBBIM_CHILD=1,RBBIM_CHILDSIZE=2,RBBIM_SIZE=4,RBBIM_STYLE=8,RBBIM_ID=16,RBBIM_HEADERSIZE=32,RBBS_NOGRIPPER=1,RBBS_FIXEDSIZE=2,RBBS_HIDDEN=8;
constexpr UINT WS_CHILD=1,WS_VISIBLE=2,TBSTYLE_FLAT=4,TBSTYLE_TOOLTIPS=8,CCS_NOPARENTALIGN=16,CCS_NODIVIDER=32,CCS_NORESIZE=64;
constexpr UINT TBSTYLE_EX_MIXEDBUTTONS=1,TBSTYLE_EX_DOUBLEBUFFER=2,TBSTATE_ENABLED=4,TBSTATE_HIDDEN=8,BTNS_BUTTON=0,BTNS_SEP=1,BTNS_AUTOSIZE=16;
constexpr int SM_CXSMICON=1,ILC_COLOR32=1,ILC_MASK=2,IMAGE_ICON=1,LR_LOADFROMFILE=1;
constexpr int COLOR_WINDOWTEXT=8;
constexpr int SW_HIDE=0,SW_SHOWNOACTIVATE=4;
constexpr wchar_t REBARCLASSNAMEW[]=L"ReBarWindow32",TOOLBARCLASSNAMEW[]=L"ToolbarWindow32";
#define LOWORD(x) ((UINT)((x)&0xffff))
#define HIWORD(x) ((UINT)(((x)>>16)&0xffff))
#define MAKELPARAM(a,b) ((LPARAM)((a)|((b)<<16)))
#define MAKELONG(a,b) MAKELPARAM(a,b)
int MulDiv(int v,int n,int d){return (v*n+d/2)/d;}
constexpr DWORD TBMF_BUTTONSPACING=4;
struct TBMETRICS{unsigned cbSize{};DWORD dwMask{};int cxPad{},cyPad{},cxBarPad{},cyBarPad{},cxButtonSpacing{},cyButtonSpacing{};};
struct SIZE{int cx{},cy{};};struct TBBUTTON{int iBitmap{},idCommand{};unsigned char fsState{},fsStyle{};INT_PTR iString{};};
struct REBARBANDINFOW{UINT cbSize{},fMask{},fStyle{};HWND hwndChild{};UINT cxMinChild{},cyMinChild{},cx{},wID{},cxHeader{};};
struct Band{HWND child;UINT id;UINT width{},header{},minChild{};bool hidden{};};struct Images{int count=0,width=0,height=0;std::vector<HICON> icons;};
constexpr DWORD CLR_NONE=0xffffffffu,CLR_DEFAULT=0xff000000u,ILD_TRANSPARENT=1,ILS_ALPHA=8;
struct IMAGELISTDRAWPARAMS{DWORD cbSize{};HIMAGELIST himl{};int i{};HDC hdcDst{};int x{},y{},cx{},cy{};COLORREF rgbBk{},rgbFg{};DWORD fStyle{},fState{},Frame{};};
int fades=0;bool fadeSucceeds=true;IMAGELISTDRAWPARAMS lastFade{};
BOOL ImageList_DrawIndirect(IMAGELISTDRAWPARAMS*p){++fades;lastFade=*p;return fadeSucceeds;}
struct Window{std::wstring type;bool alive=true,enabled=true,visible=true,dynamicMaxSize=false;int textRows=-1,spacing=-1,clientWidth=1200;HWND parent{};HIMAGELIST imgList{},hotList{},pressedList{},disabledList{};std::vector<Band>bands;std::vector<TBBUTTON>buttons;Proc subclass{};UINT_PTR id{};DWORD_PTR data{};HANDLE owner{};};
std::vector<std::unique_ptr<Window>>windows;int failAtInsert=-1,insertCount=0,imagesLive=0,defaultIcons=0,customIcons=0;bool closeDuringInsert=false,failDestroy=false,failDeleteBand=false,failBandInfo=false,failIdLookup=false,insertThenFail=false,reportDeleteWithoutRemoving=false;
std::vector<int> imageSizes, customSizes, defaultSizes;
int replacedIcons=0;COLORREF mockBackground=0,mockSystemText=0,mockNavigationColor=0;bool mockBackgroundAvailable=false,mockNavigationAvailable=false;ULONGLONG mockTicks=10000;
HWND Make(const wchar_t*name,HWND parent=nullptr){auto p=std::make_unique<Window>();p->type=name;p->parent=parent;auto h=p.get();windows.push_back(std::move(p));return h;}
LONG InterlockedIncrement(LONG*p){return ++*p;}LONG InterlockedDecrement(LONG*p){return --*p;}BOOL IsWindow(HWND w){return w&&w->alive;}
HANDLE GetPropW(HWND w,const wchar_t*){return w?w->owner:nullptr;}
BOOL SetPropW(HWND w,const wchar_t*,HANDLE p){w->owner=p;return TRUE;}
HANDLE RemovePropW(HWND w,const wchar_t*){auto p=w->owner;w->owner=nullptr;return p;}
BOOL SetWindowSubclass(HWND w,Proc p,UINT_PTR id,DWORD_PTR data){w->subclass=p;w->id=id;w->data=data;return TRUE;}
BOOL RemoveWindowSubclass(HWND w,Proc p,UINT_PTR){if(w->subclass==p){w->subclass=nullptr;w->data=0;}return TRUE;}
int listeners=0;BOOL AddClipboardFormatListener(HWND){++listeners;return TRUE;}BOOL RemoveClipboardFormatListener(HWND){--listeners;return TRUE;}
LRESULT SendMessageW(HWND h,UINT msg,WPARAM w,LPARAM l);
LRESULT DefSubclassProc(HWND h,UINT msg,WPARAM w,LPARAM l){
 if(msg==TB_HIDEBUTTON||msg==TB_SETSTATE||msg==TB_ADDBUTTONSW||msg==TB_INSERTBUTTONW||msg==TB_GETMAXSIZE)return SendMessageW(h,msg,w,l);
 return 0;
}BOOL DestroyWindow(HWND w){if(failDestroy)return FALSE;if(w){if(w->subclass)w->subclass(w,WM_NCDESTROY,0,0,w->id,w->data);w->alive=false;}return TRUE;}
void*GetModuleHandleW(void*){return nullptr;}
BOOL EnableWindow(HWND w,BOOL on){if(w)w->enabled=on;return TRUE;}BOOL ShowWindow(HWND w,int how){if(w)w->visible=(how!=SW_HIDE);return TRUE;}
BOOL IsWindowVisible(HWND w){return w&&w->visible;}
BOOL GetClientRect(HWND w,RECT*r){if(!w||!r)return FALSE;*r={0,0,w->clientWidth,36};return TRUE;}
BOOL GetWindowRect(HWND w,RECT*r){if(!w||!r)return FALSE;*r={0,0,100,32};return TRUE;}
HWND CreateWindowExW(int,const wchar_t*name,const wchar_t*,unsigned,int,int,int,int,HWND parent,void*,void*,void*){return Make(name,parent);}
HWND GetParent(HWND w){return w?w->parent:nullptr;}
HWND FindWindowExW(HWND p,HWND after,const wchar_t*name,const wchar_t*){bool seen=!after;for(auto &w:windows){if(!seen){if(w.get()==after)seen=true;continue;}if(w->parent==p&&w->alive&&(!name||w->type==name))return w.get();}return nullptr;}
int GetSystemMetrics(int){return 16;}HIMAGELIST ImageList_Create(int w,int h,int,int,int){assert(w>=1&&h>=1);imageSizes.push_back(w);imagesLive++;return new Images{0,w,h,{}};}
HICON CloneMockIcon(HICON ic){if(!ic)return nullptr;return new Icon{ic->color?new Bitmap(*ic->color):nullptr,ic->pixels};}
int ImageList_AddIcon(HIMAGELIST h,HICON icon){h->icons.push_back(CloneMockIcon(icon));return h->count++;}BOOL ImageList_Destroy(HIMAGELIST h){for(auto*ic:h->icons){if(ic){delete ic->color;delete ic;}}delete h;imagesLive--;return TRUE;}
BOOL ImageList_GetIconSize(HIMAGELIST list,int*w,int*h){*w=list->width;*h=list->height;return TRUE;}
int ImageList_ReplaceIcon(HIMAGELIST list,int i,HICON icon){assert(i>=0&&i<list->count);if(list->icons[i]){delete list->icons[i]->color;delete list->icons[i];}list->icons[i]=CloneMockIcon(icon);++replacedIcons;return i;}
HICON ImageList_GetIcon(HIMAGELIST list,int i,UINT){if(!list||i<0||i>=static_cast<int>(list->icons.size())||!list->icons[i])return nullptr;return CloneMockIcon(list->icons[i]);}
int drawnTravelIndex=-1;HIMAGELIST drawnTravelList=nullptr;int travelDraws=0;
BOOL ImageList_Draw(HIMAGELIST list,int i,HDC,int,int,UINT){++travelDraws;drawnTravelList=list;drawnTravelIndex=i;return TRUE;}
int themeButtonDraws=0;
bool mockToolbarThemeDefined=false;COLORREF mockThemeColors[5]={};COLORREF mockDrawnBg=CLR_INVALID;
HTHEME OpenThemeData(HWND,const wchar_t*){return reinterpret_cast<HTHEME>(1);}
int IsThemePartDefined(HTHEME,int,int){return mockToolbarThemeDefined?1:0;}
HRESULT GetThemeColor(HTHEME,int,int state,int prop,COLORREF*out){if(!mockToolbarThemeDefined||prop!=TMT_TEXTCOLOR||state<1||state>4)return E_FAIL;*out=mockThemeColors[state];return S_OK;}
COLORREF GetPixel(HDC,int,int){return mockDrawnBg;}
int DrawThemeBackground(HTHEME,HDC,int,int,const RECT*,const RECT*){++themeButtonDraws;return 0;}
int CloseThemeData(HTHEME){return 0;}
HDC GetDC(HWND){return reinterpret_cast<HDC>(1);}
int ReleaseDC(HWND,HDC){return 1;}
HDC CreateCompatibleDC(HDC){return reinterpret_cast<HDC>(1);}
int DeleteDC(HDC){return 1;}
HBITMAP CreateDIBSection(HDC,const BITMAPINFO*info,UINT,void**pixels,HANDLE,DWORD){auto*b=new Bitmap{info->bmiHeader.biWidth,-info->bmiHeader.biHeight,std::vector<DWORD>(static_cast<size_t>(info->bmiHeader.biWidth)*(-info->bmiHeader.biHeight),0)};*pixels=b->pixels.data();return b;}
HBITMAP CreateBitmap(int w,int h,UINT,UINT,const void*){return new Bitmap{w,h,{}};}
int DeleteObject(HBITMAP b){delete b;return 1;}
int GetObjectW(HBITMAP b,int sz,void*out){if(!b||sz!=sizeof(BITMAP))return 0;auto*bm=static_cast<BITMAP*>(out);bm->bmWidth=b->w;bm->bmHeight=b->h;return sz;}
BOOL GetIconInfo(HICON icon,ICONINFO*info){if(!icon||!icon->color)return FALSE;info->fIcon=TRUE;info->hbmColor=new Bitmap(*icon->color);info->hbmMask=new Bitmap{icon->color->w,icon->color->h,{}};return TRUE;}
int GetDIBits(HDC,HBITMAP b,UINT,UINT rows,void*out,const BITMAPINFO*,UINT){if(!b||b->pixels.empty()||static_cast<int>(rows)!=b->h)return 0;std::copy(b->pixels.begin(),b->pixels.end(),static_cast<DWORD*>(out));return b->h;}
HICON CreateIconIndirect(const ICONINFO*info){auto*ic=new Icon{};ic->color=new Bitmap(*info->hbmColor);ic->pixels=info->hbmColor->pixels;return ic;}
int repaintUpdates=0;
BOOL InvalidateRect(HWND,const void*,BOOL){return TRUE;}
BOOL UpdateWindow(HWND h){if(h)++repaintUpdates;return TRUE;}
ULONGLONG GetTickCount64(){return mockTicks;}COLORREF GetSysColor(int){return mockSystemText;}
void*LoadImageW(void*,const wchar_t*,int,int w,int h,int){assert(w==h);customSizes.push_back(w);customIcons++;return new Icon{};}BOOL DestroyIcon(HICON ic){if(ic){delete ic->color;delete ic;}return TRUE;}
bool triggerRebarSizeOnDelete=false;
LRESULT SendMessageW(HWND h,UINT msg,WPARAM w,LPARAM l){
 if(msg==RB_IDTOINDEX){if(failIdLookup)return -1;for(unsigned i=0;i<h->bands.size();i++)if(h->bands[i].id==w)return i;return -1;}
 if(msg==RB_GETBANDCOUNT)return h->bands.size();
 if(msg==RB_GETBANDINFOW){if(failBandInfo||w>=h->bands.size())return 0;auto p=(REBARBANDINFOW*)l;auto &b=h->bands[w];p->hwndChild=b.child;p->cxMinChild=b.minChild;p->cyMinChild=28;p->cx=b.width;p->cxHeader=b.header;p->fStyle=b.hidden?RBBS_HIDDEN:0;return 1;}
 if(msg==RB_SETBANDINFOW){if(w>=h->bands.size())return 0;auto p=(REBARBANDINFOW*)l;auto &b=h->bands[w];if(p->fMask&RBBIM_CHILDSIZE)b.minChild=p->cxMinChild;if(p->fMask&RBBIM_SIZE)b.width=p->cx;return 1;}
 if(msg==RB_SHOWBAND){if(w>=h->bands.size())return 0;h->bands[w].hidden=(l==0);return 1;}
 if(msg==RB_INSERTBANDW){if(insertCount++==failAtInsert)return 0;if(closeDuringInsert){h->subclass(h,WM_NCDESTROY,0,0,h->id,h->data);h->alive=false;return 1;}auto p=(REBARBANDINFOW*)l;assert(p->fMask&RBBIM_HEADERSIZE);h->bands.insert(h->bands.begin()+w,{p->hwndChild,p->wID,p->cx,p->cxHeader,p->cxMinChild,false});return insertThenFail?0:1;}
 if(msg==RB_DELETEBAND){if(failDeleteBand||w>=h->bands.size())return 0;if(!reportDeleteWithoutRemoving)h->bands.erase(h->bands.begin()+w);if(triggerRebarSizeOnDelete&&h->subclass)h->subclass(h,WM_SIZE,0,0,h->id,h->data);return 1;}
 if(msg==TB_ADDSTRINGW)return 0;
 if(msg==TB_BUTTONCOUNT)return h->buttons.size();
 if(msg==TB_GETBUTTON){if(w>=h->buttons.size())return FALSE;*reinterpret_cast<TBBUTTON*>(l)=h->buttons[w];return TRUE;}
 if(msg==TB_GETIMAGELIST)return reinterpret_cast<LRESULT>(h->imgList);
 if(msg==TB_GETHOTIMAGELIST)return reinterpret_cast<LRESULT>(h->hotList);
 if(msg==TB_GETPRESSEDIMAGELIST)return reinterpret_cast<LRESULT>(h->pressedList);
 if(msg==TB_GETDISABLEDIMAGELIST)return reinterpret_cast<LRESULT>(h->disabledList);
 if(msg==TB_GETBUTTONSIZE)return MAKELPARAM(35,32);
 if(msg==TB_ADDBUTTONSW){auto p=(TBBUTTON*)l;h->buttons.assign(p,p+w);return 1;}
 if(msg==TB_INSERTBUTTONW){auto p=(TBBUTTON*)l;size_t idx=std::min(static_cast<size_t>(w),h->buttons.size());h->buttons.insert(h->buttons.begin()+idx,*p);return 1;}
 if(msg==TB_ENABLEBUTTON){for(auto &button:h->buttons)if(button.idCommand==static_cast<int>(w)){if(l)button.fsState|=TBSTATE_ENABLED;else button.fsState&=~TBSTATE_ENABLED;}return 1;}
 if(msg==TB_GETSTATE){for(const auto &button:h->buttons)if(button.idCommand==static_cast<int>(w))return button.fsState;return 0;}
 if(msg==TB_SETSTATE){for(auto &button:h->buttons)if(button.idCommand==static_cast<int>(w)){button.fsState=static_cast<BYTE>(l&0xffu);}return 1;}
 if(msg==TB_HIDEBUTTON){for(auto &button:h->buttons)if(button.idCommand==static_cast<int>(w)){if(l)button.fsState|=TBSTATE_HIDDEN;else button.fsState&=~TBSTATE_HIDDEN;}return 1;}
 if(msg==TB_GETMAXSIZE){auto p=(SIZE*)l;if(h->dynamicMaxSize||(h->parent&&h->parent->dynamicMaxSize)){int vis=0;for(const auto &b:h->buttons)if(!(b.fsState&TBSTATE_HIDDEN))++vis;p->cx=vis*35;}else p->cx=150;p->cy=28;return 1;}
 if(msg==TB_SETMAXTEXTROWS){h->textRows=w;return 1;}
 if(msg==TB_SETMETRICS){auto p=(TBMETRICS*)l;assert(p->dwMask==TBMF_BUTTONSPACING);h->spacing=p->cxButtonSpacing;return 1;}
 return 0;
}
namespace TharaNav {
constexpr wchar_t ownerProp[]=L"owner";constexpr UINT_PTR toolbarSubclass=0x544e3154,clipboardSubclass=0x544e3143,addressRefreshSubclass=0x544e3141,upBandSubclass=0x544e3155;constexpr UINT commandBase=0x7310,bandBase=0x7a910000;constexpr unsigned ToolbarCount=9,FullToolbarCount=ToolbarCount+2,SpacerCount=8,LayoutOrderCount=FullToolbarCount+SpacerCount;constexpr DWORD ToolbarMask=511,FullToolbarMask=(1u<<FullToolbarCount)-1,SpacerMask=(1u<<SpacerCount)-1;
constexpr wchar_t ToolbarOwnerProperty[]=L"frameowner";
LONG locks=0;
bool ClaimToolbarOwner(HWND frame,void*owner){if(!IsWindow(frame))return false;HANDLE current=GetPropW(frame,ToolbarOwnerProperty);return current?current==owner:SetPropW(frame,ToolbarOwnerProperty,owner)!=FALSE;}
void ReleaseToolbarOwner(HWND frame,void*owner){if(IsWindow(frame)&&GetPropW(frame,ToolbarOwnerProperty)==owner)RemovePropW(frame,ToolbarOwnerProperty);}
void AbandonToolbarOwner(HWND frame,void*owner){if(IsWindow(frame)&&GetPropW(frame,ToolbarOwnerProperty)==owner)SetPropW(frame,ToolbarOwnerProperty,reinterpret_cast<void*>(1));}
enum class FileAction {Copy,Paste,Cut,Delete,Rename,Refresh,NewFolder,Selection,ViewMode,GoBack,GoForward};struct SelectionCycle{};
constexpr FileAction actions[]={FileAction::Copy,FileAction::Paste,FileAction::Cut,FileAction::Delete,FileAction::Rename,FileAction::Refresh,FileAction::NewFolder,FileAction::Selection,FileAction::ViewMode,FileAction::GoBack,FileAction::GoForward};
struct ToolbarSettings{DWORD enabled=0,right=0,revision=0;bool altBackground=false;DWORD left=0;bool customColor=false;COLORREF iconColor=0;unsigned char order[ToolbarCount]={0,1,2,3,4,5,6,7,8};unsigned char travelPos[2]={0,0};unsigned char fullOrder[FullToolbarCount]={0,1,2,3,4,5,6,7,8,9,10};DWORD travelMask=0;DWORD spacerEnabled=0,spacerLeft=0,spacerRight=0;unsigned char layoutOrder[LayoutOrderCount]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18};bool operator!=(const ToolbarSettings&o)const{if(enabled!=o.enabled||right!=o.right||revision!=o.revision||altBackground!=o.altBackground||left!=o.left||customColor!=o.customColor||iconColor!=o.iconColor||travelMask!=o.travelMask||spacerEnabled!=o.spacerEnabled||spacerLeft!=o.spacerLeft||spacerRight!=o.spacerRight||travelPos[0]!=o.travelPos[0]||travelPos[1]!=o.travelPos[1])return true;for(unsigned i=0;i<ToolbarCount;++i)if(order[i]!=o.order[i])return true;for(unsigned i=0;i<FullToolbarCount;++i)if(fullOrder[i]!=o.fullOrder[i])return true;for(unsigned i=0;i<LayoutOrderCount;++i)if(layoutOrder[i]!=o.layoutOrder[i])return true;return false;}};
DWORD mockTheme=0;UINT mockDpi=96;COLORREF mockInk=0x101010;std::vector<COLORREF> inks;
std::wstring ReadToolbarIcon(unsigned i,bool){return i==0?L"sample.ico":L"";}HICON DefaultIcon(unsigned,int size,COLORREF ink){defaultSizes.push_back(size);defaultIcons++;inks.push_back(ink);return new Icon{};}HICON TravelActionIcon(unsigned,int size,COLORREF ink){defaultSizes.push_back(size);defaultIcons++;inks.push_back(ink);return new Icon{};}
HWND mockBackToolbar=nullptr;
HWND BackToolbar(HWND){return mockBackToolbar;}DWORD ClassicThemeKey(){return mockTheme;}COLORREF ClassicIconColor(HWND,DWORD){return mockInk;}UINT ClassicDpi(HWND){return mockDpi;}
bool ReadToolbarBackground(HWND,COLORREF &color){if(!mockBackgroundAvailable)return false;color=mockBackground;return true;}
bool SampleNavigationIconColor(HWND,COLORREF &color,const COLORREF*){if(!mockNavigationAvailable)return false;color=mockNavigationColor;return true;}
int requestedUpdates=0,invalidations=0;void RequestFrameUpdate(HWND){++requestedUpdates;}void InvalidateToolbarState(HWND){++invalidations;}
std::vector<FileAction> invoked;struct ClassicToolbar;ClassicToolbar **stopOnClick=nullptr;
void StopClassicToolbar(ClassicToolbar*&);void RunFileAction(HWND,FileAction a,SelectionCycle*){invoked.push_back(a);if(stopOnClick)StopClassicToolbar(*stopOnClick);}
bool IsClass(HWND h,const wchar_t*n){return h&&h->type==n;}
int folderDraws=0;bool folderDrawSucceeds=true,folderDrawPressed=false;
bool DrawFolderCommand(HWND,HIMAGELIST,int,unsigned,bool,bool,COLORREF,void*,const RECT&,bool pressed){++folderDraws;folderDrawPressed=pressed;return folderDrawSucceeds;}
#include "ClassicToolbarImpl.inc"
}
int main(){using namespace TharaNav;
 auto frame=Make(L"CabinetWClass");auto rebar=Make(REBARCLASSNAMEW,frame);auto travel=Make(L"TravelBand",rebar);auto up=Make(L"UpBand",rebar);auto address=Make(L"Address Band Root",rebar);auto search=Make(L"UniversalSearchBand",rebar);
 rebar->bands={{travel,1},{up,2},{address,3},{search,4}};
 ToolbarSettings config{127,(1u<<1)|(1u<<5),1};ClassicToolbar*t=nullptr;
 assert(UpdateClassicToolbar(t,frame,rebar,config));assert(t&&rebar->bands.size()==6&&imagesLive==2&&customIcons==1&&defaultIcons==6);
 assert(listeners==2);
 assert(imageSizes.size()==2&&imageSizes[0]==16&&imageSizes[1]==16&&customSizes.back()==16);
 for(int size:defaultSizes)assert(size==16);
 ClassicToolbar*other=nullptr;assert(!UpdateClassicToolbar(other,frame,rebar,config)&&!other&&rebar->bands.size()==6&&imagesLive==2);
 HWND left=t->parts[0].toolbar,right=t->parts[1].toolbar;
 assert(rebar->bands[0].child==travel&&rebar->bands[1].child==up&&rebar->bands[2].child==left&&rebar->bands[3].child==address&&rebar->bands[4].child==search&&rebar->bands[5].child==right);
 assert(left->buttons.size()==5&&right->buttons.size()==2&&right->buttons[0].idCommand==0x7311&&right->buttons[1].idCommand==0x7315);
 assert(left->spacing==4&&right->spacing==4);
 for(auto b:right->buttons)assert(!(b.fsStyle&BTNS_SEP));
 assert(left->textRows==0&&right->textRows==0&&rebar->bands[2].width==150&&rebar->bands[5].width==150);
 assert(rebar->bands[5].header==0&&rebar->bands[5].width==rebar->bands[5].minChild);
 for(auto b:left->buttons)assert(!(b.fsStyle&BTNS_AUTOSIZE));
 for(auto color:inks)assert(color==mockInk);
 auto leftImages=t->parts[0].images;auto rightImages=t->parts[1].images;int inserted=insertCount;
 mockBackgroundAvailable=true;mockBackground=0x00080808;mockSystemText=0;
 assert(UpdateClassicToolbar(t,frame,rebar,config));
 assert(t->parts[0].renderedColor==0x00f5f5f5&&t->parts[1].renderedColor==0x00f5f5f5);
 assert(t->parts[0].images==leftImages&&t->parts[1].images==rightImages&&insertCount==inserted&&rebar->bands.size()==6);
 assert(replacedIcons==6&&customIcons==1&&!(t->parts[0].defaultIcons&1));
 for(int repeat=0;repeat<100;++repeat)assert(UpdateClassicToolbar(t,frame,rebar,config));
 assert(replacedIcons==6&&insertCount==inserted&&rebar->bands.size()==6);
 mockNavigationAvailable=true;mockNavigationColor=0x00aaaaaa;t->themeDirty=true;++mockTicks;
 assert(UpdateClassicToolbar(t,frame,rebar,config));assert(t->parts[0].renderedColor==mockNavigationColor&&replacedIcons==12&&customIcons==1);
 mockNavigationAvailable=false;
 mockBackground=0x00ffffff;mockTicks+=2500;assert(UpdateClassicToolbar(t,frame,rebar,config));
 assert(t->parts[0].renderedColor==mockInk&&t->parts[1].renderedColor==mockInk&&replacedIcons==18&&customIcons==1);
 mockBackgroundAvailable=false;
 mockTheme=1;mockInk=0xf0f0f0;mockDpi=192;assert(UpdateClassicToolbar(t,frame,rebar,config));
 assert(rebar->bands.size()==6&&rebar->bands[5].width==150&&t->iconColor==mockInk&&t->dpi==192);
 assert(imageSizes[imageSizes.size()-1]==32&&imageSizes[imageSizes.size()-2]==32&&customSizes.back()==32&&defaultSizes.back()==32);
 mockDpi=120;assert(UpdateClassicToolbar(t,frame,rebar,config));assert(imageSizes.back()==20&&customSizes.back()==20&&defaultSizes.back()==20);
 mockDpi=144;assert(UpdateClassicToolbar(t,frame,rebar,config));assert(imageSizes.back()==24&&customSizes.back()==24&&defaultSizes.back()==24);
 mockDpi=192;assert(UpdateClassicToolbar(t,frame,rebar,config));assert(imageSizes.back()==32&&rebar->bands.size()==6);
 mockInk=0xe0e0e0;RebarMessage(rebar,WM_THEMECHANGED,0,0,0,(DWORD_PTR)t);assert(t->themeDirty&&requestedUpdates==1);
 assert(UpdateClassicToolbar(t,frame,rebar,config)&&t->iconColor==mockInk&&rebar->bands.size()==6);
 left=t->parts[0].toolbar;right=t->parts[1].toolbar;
 // New buttons start disabled until Explorer reports available operations.
 for(auto b:left->buttons)assert(!(b.fsState&TBSTATE_ENABLED));
 RebarMessage(rebar,WM_COMMAND,0x7310,(LPARAM)left,0,(DWORD_PTR)t);assert(invoked.empty());
 SetClassicToolbarAvailability(t,127);
 for(auto b:left->buttons)assert(b.fsState&TBSTATE_ENABLED);
 ClipboardMessage(left,WM_CLIPBOARDUPDATE,0,0,0,(DWORD_PTR)t);assert(invalidations==1);
 // Only our own enabled buttons use the alternate style, and only while hot.
 NMCUSTOMDRAW draw{};draw.hdr.hwndFrom=left;draw.hdr.code=static_cast<UINT>(NM_CUSTOMDRAW);draw.dwDrawStage=CDDS_PREPAINT;
 assert(RebarMessage(rebar,WM_NOTIFY,0,(LPARAM)&draw,0,(DWORD_PTR)t)==CDRF_NOTIFYITEMDRAW);
 draw.dwDrawStage=CDDS_ITEMPREPAINT;draw.dwItemSpec=0x7310;draw.uItemState=CDIS_DISABLED;
 draw.hdc=reinterpret_cast<void*>(1);draw.rc={10,20,50,60};
 assert(RebarMessage(rebar,WM_NOTIFY,0,(LPARAM)&draw,0,(DWORD_PTR)t)==CDRF_SKIPDEFAULT);
 assert(fades==1&&lastFade.i==t->parts[0].imageIndex[0]&&lastFade.Frame==160&&lastFade.fState==ILS_ALPHA);
 assert(lastFade.fStyle==ILD_TRANSPARENT&&lastFade.rgbBk==CLR_NONE&&lastFade.x==14&&lastFade.y==24);
 fadeSucceeds=false;assert(RebarMessage(rebar,WM_NOTIFY,0,(LPARAM)&draw,0,(DWORD_PTR)t)==0);fadeSucceeds=true;
 draw.dwDrawStage=CDDS_PREPAINT;draw.uItemState=0;
 t->settings.altBackground=true;
 assert(RebarMessage(rebar,WM_NOTIFY,0,(LPARAM)&draw,0,(DWORD_PTR)t)==CDRF_NOTIFYITEMDRAW);
 draw.dwDrawStage=CDDS_ITEMPREPAINT;draw.dwItemSpec=0x7310;
 assert(RebarMessage(rebar,WM_NOTIFY,0,(LPARAM)&draw,0,(DWORD_PTR)t)==0&&folderDraws==0);
 draw.uItemState=CDIS_HOT;
 assert(RebarMessage(rebar,WM_NOTIFY,0,(LPARAM)&draw,0,(DWORD_PTR)t)==CDRF_SKIPDEFAULT&&folderDraws==1&&!folderDrawPressed);
 draw.uItemState=CDIS_HOT|CDIS_DISABLED;
 assert(RebarMessage(rebar,WM_NOTIFY,0,(LPARAM)&draw,0,(DWORD_PTR)t)==CDRF_SKIPDEFAULT&&folderDraws==1&&fades==3);
 draw.uItemState=CDIS_SELECTED;
 assert(RebarMessage(rebar,WM_NOTIFY,0,(LPARAM)&draw,0,(DWORD_PTR)t)==CDRF_SKIPDEFAULT&&folderDraws==2&&folderDrawPressed);
 folderDrawSucceeds=false;assert(RebarMessage(rebar,WM_NOTIFY,0,(LPARAM)&draw,0,(DWORD_PTR)t)==0&&folderDraws==3);folderDrawSucceeds=true;
 draw.hdr.hwndFrom=address;assert(RebarMessage(rebar,WM_NOTIFY,0,(LPARAM)&draw,0,(DWORD_PTR)t)==0&&folderDraws==3);
 draw.hdr.hwndFrom=right;draw.dwItemSpec=0x7310;assert(RebarMessage(rebar,WM_NOTIFY,0,(LPARAM)&draw,0,(DWORD_PTR)t)==0&&folderDraws==3);
 draw.dwItemSpec=0x7311;assert(RebarMessage(rebar,WM_NOTIFY,0,(LPARAM)&draw,0,(DWORD_PTR)t)==CDRF_SKIPDEFAULT&&folderDraws==4);
 t->settings.altBackground=false;
 RebarMessage(rebar,WM_COMMAND,0x7311,(LPARAM)left,0,(DWORD_PTR)t);assert(invoked.empty());
 for(auto b:left->buttons)if(!(b.fsStyle&BTNS_SEP))RebarMessage(rebar,WM_COMMAND,b.idCommand,(LPARAM)left,0,(DWORD_PTR)t);
 for(auto b:right->buttons)if(!(b.fsStyle&BTNS_SEP))RebarMessage(rebar,WM_COMMAND,b.idCommand,(LPARAM)right,0,(DWORD_PTR)t);
 assert(invoked.size()==7&&invoked[5]==FileAction::Paste&&invoked[6]==FileAction::Refresh);
 RebarMessage(rebar,WM_COMMAND,0x7310,(LPARAM)address,0,(DWORD_PTR)t);assert(invoked.size()==7);
 config={1u<<6,1u<<6,2};assert(UpdateClassicToolbar(t,frame,rebar,config));assert(!left->alive&&!right->alive&&rebar->bands.size()==5&&imagesLive==1&&t->parts[1].toolbar->buttons.size()==1);
 StopClassicToolbar(t);assert(!t&&rebar->bands.size()==4&&imagesLive==0&&rebar->bands[2].child==address&&rebar->bands[3].child==search);
 config={127,1,3};failAtInsert=insertCount+1;assert(!UpdateClassicToolbar(t,frame,rebar,config)&&!t&&rebar->bands.size()==4&&!rebar->subclass&&imagesLive==0);failAtInsert=-1;
 assert(UpdateClassicToolbar(t,frame,rebar,config));left=t->parts[0].toolbar;SetClassicToolbarAvailability(t,127);stopOnClick=&t;RebarMessage(rebar,WM_COMMAND,0x7312,(LPARAM)left,0,(DWORD_PTR)t);stopOnClick=nullptr;
 assert(!t&&!left->alive&&rebar->bands.size()==4&&imagesLive==0);
 closeDuringInsert=true;assert(!UpdateClassicToolbar(t,frame,rebar,config)&&!t&&!rebar->alive&&imagesLive==0);
 closeDuringInsert=false;auto frame2=Make(L"CabinetWClass");auto rebar2=Make(REBARCLASSNAMEW,frame2);auto up2=Make(L"UpBand",rebar2);rebar2->bands={{up2,2}};
 config={1,0,4};assert(UpdateClassicToolbar(t,frame2,rebar2,config));auto surviving=t->parts[0].toolbar;auto imageList=t->parts[0].images;
 failDestroy=true;StopClassicToolbar(t);assert(t&&surviving->alive&&frame2->owner==t&&imagesLive==1);
 failDestroy=false;StopClassicToolbar(t);assert(!t&&!surviving->alive&&imagesLive==0);(void)imageList;frame2->alive=false;
 auto frame3=Make(L"CabinetWClass");auto rebar3=Make(REBARCLASSNAMEW,frame3);auto up3=Make(L"UpBand",rebar3);rebar3->bands={{up3,2}};
 config={1,0,4};assert(UpdateClassicToolbar(t,frame3,rebar3,config));assert(rebar3->bands.size()==2);
 failDeleteBand=true;++config.revision;
 for(int i=0;i<100;i++){assert(!UpdateClassicToolbar(t,frame3,rebar3,config));assert(t&&rebar3->bands.size()==2);}
 failDeleteBand=false;assert(UpdateClassicToolbar(t,frame3,rebar3,config)&&rebar3->bands.size()==2);
 failIdLookup=true;assert(UpdateClassicToolbar(t,frame3,rebar3,config)&&rebar3->bands.size()==2);failIdLookup=false;
 failBandInfo=true;for(int i=0;i<100;i++){assert(!UpdateClassicToolbar(t,frame3,rebar3,config));assert(t&&rebar3->bands.size()==2);}failBandInfo=false;
 assert(UpdateClassicToolbar(t,frame3,rebar3,config)&&rebar3->bands.size()==2);StopClassicToolbar(t);assert(!t&&rebar3->bands.size()==1&&imagesLive==0);
 insertThenFail=true;assert(!UpdateClassicToolbar(t,frame3,rebar3,config)&&!t&&rebar3->bands.size()==1&&imagesLive==0);insertThenFail=false;
 auto frame4=Make(L"CabinetWClass");auto rebar4=Make(REBARCLASSNAMEW,frame4);auto up4=Make(L"UpBand",rebar4);rebar4->bands={{up4,2}};
 config={3,2,8};assert(UpdateClassicToolbar(t,frame4,rebar4,config)&&rebar4->bands.size()==3);
 ++config.revision;reportDeleteWithoutRemoving=true;
 for(int i=0;i<100;i++){assert(!UpdateClassicToolbar(t,frame4,rebar4,config));assert(t&&rebar4->bands.size()==3);}
 reportDeleteWithoutRemoving=false;assert(UpdateClassicToolbar(t,frame4,rebar4,config)&&rebar4->bands.size()==3);StopClassicToolbar(t);assert(!t&&rebar4->bands.size()==1&&imagesLive==0);
 auto frame5=Make(L"CabinetWClass");auto rebar5=Make(REBARCLASSNAMEW,frame5);auto up5=Make(L"UpBand",rebar5);rebar5->bands={{up5,2}};
 config={1,0,9};assert(UpdateClassicToolbar(t,frame5,rebar5,config));auto abandoned=t->parts[0].toolbar;auto abandonedImages=t->parts[0].images;
 failDeleteBand=true;StopClassicToolbar(t);assert(t);AbandonClassicToolbar(t);
 assert(!t&&!rebar5->subclass&&!abandoned->owner&&!abandoned->enabled&&!abandoned->visible&&frame5->owner==reinterpret_cast<void*>(1));
 failDeleteBand=false;assert(!UpdateClassicToolbar(t,frame5,rebar5,config)&&!t);DestroyWindow(abandoned);ImageList_Destroy(abandonedImages);assert(imagesLive==0);
 // The navigation bar is already painted: choose its readable color before
 // building icons, so the first periodic check does not recolor them.
 auto frame6=Make(L"CabinetWClass");auto rebar6=Make(REBARCLASSNAMEW,frame6);auto travel6=Make(L"TravelBand",rebar6);auto up6=Make(L"UpBand",rebar6);rebar6->bands={{travel6,1},{up6,2}};
 mockBackgroundAvailable=true;mockBackground=0x00080808;mockSystemText=0;mockInk=0;mockNavigationAvailable=true;mockNavigationColor=0x00aaaaaa;
 config={7,2,10};assert(UpdateClassicToolbar(t,frame6,rebar6,config));
 assert(t->parts[0].renderedColor==mockNavigationColor&&t->parts[1].renderedColor==mockNavigationColor&&inks.back()==mockNavigationColor);
 int oldReplaced=replacedIcons,oldInserted=insertCount;mockTicks+=2500;
 assert(UpdateClassicToolbar(t,frame6,rebar6,config));assert(replacedIcons==oldReplaced&&insertCount==oldInserted&&rebar6->bands.size()==4);
 StopClassicToolbar(t);assert(!t&&imagesLive==0);mockBackgroundAvailable=false;mockNavigationAvailable=false;
 // Mix positions in one window and keep a frame inset and 4-DIP icon gaps.
 auto frame7=Make(L"CabinetWClass");auto rb7=Make(REBARCLASSNAMEW,frame7);
 auto tr7=Make(L"TravelBand",rb7);auto up7=Make(L"UpBand",rb7);auto ad7=Make(L"Address Band Root",rb7);auto sr7=Make(L"UniversalSearchBand",rb7);auto other7=Make(L"OtherBand",rb7);
 rb7->bands={{tr7,1},{up7,2},{ad7,3},{sr7,4},{other7,5}};
 mockDpi=96;config={127,(1u<<1)|(1u<<5),20};config.left=(1u<<2)|(1u<<4);
 assert(UpdateClassicToolbar(t,frame7,rb7,config));auto outer=t->parts[2].toolbar;auto middle=t->parts[0].toolbar;auto end=t->parts[1].toolbar;
 assert(rb7->bands.size()==8&&rb7->bands[0].child==outer&&rb7->bands[1].child==tr7&&rb7->bands[2].child==up7&&rb7->bands[3].child==middle&&rb7->bands[4].child==ad7&&rb7->bands[5].child==sr7&&rb7->bands[6].child==end&&rb7->bands[7].child==other7);
 assert(outer->buttons.size()==2&&end->buttons.size()==2);
 for(auto b:outer->buttons)assert(!(b.fsStyle&BTNS_SEP));
 for(auto b:end->buttons)assert(!(b.fsStyle&BTNS_SEP));
 assert(outer->spacing==4&&middle->spacing==4&&end->spacing==4);
 // Left keeps its 8-DIP header; right uses its existing native padding.
 assert(rb7->bands[0].header==8&&rb7->bands[0].width-rb7->bands[0].minChild==8);
 assert(rb7->bands[6].header==0&&rb7->bands[6].width==rb7->bands[6].minChild);
 assert(rb7->bands[3].header==0&&rb7->bands[3].width==rb7->bands[3].minChild);
 int stableInsert=insertCount;for(int i=0;i<100;i++)assert(UpdateClassicToolbar(t,frame7,rb7,config));assert(rb7->bands.size()==8&&insertCount==stableInsert);
 SetClassicToolbarAvailability(t,127);
 size_t beforeActions=invoked.size();RebarMessage(rb7,WM_COMMAND,0x7312,(LPARAM)outer,0,(DWORD_PTR)t);assert(invoked.size()==beforeActions+1&&invoked.back()==FileAction::Cut);
 RebarMessage(rb7,WM_COMMAND,0x7312,(LPARAM)middle,0,(DWORD_PTR)t);assert(invoked.size()==beforeActions+1);
 mockDpi=192;assert(UpdateClassicToolbar(t,frame7,rb7,config));outer=t->parts[2].toolbar;end=t->parts[1].toolbar;
 assert(outer->spacing==8&&end->spacing==8);
 assert(rb7->bands[0].header==16&&rb7->bands[0].width-rb7->bands[0].minChild==16);
 assert(rb7->bands[6].header==0&&rb7->bands[6].width==rb7->bands[6].minChild);
 for(auto b:outer->buttons)assert(!(b.fsStyle&BTNS_SEP));
 for(auto b:end->buttons)assert(!(b.fsStyle&BTNS_SEP));
 // A left-position command also gets the optional folder-hover treatment.
 SetClassicToolbarAvailability(t,127);
 t->settings.altBackground=true;NMCUSTOMDRAW leftDraw{};leftDraw.hdr.hwndFrom=outer;leftDraw.hdr.code=static_cast<UINT>(NM_CUSTOMDRAW);leftDraw.dwDrawStage=CDDS_ITEMPREPAINT;leftDraw.dwItemSpec=0x7312;leftDraw.uItemState=CDIS_HOT;
 assert(RebarMessage(rb7,WM_NOTIFY,0,(LPARAM)&leftDraw,0,(DWORD_PTR)t)==CDRF_SKIPDEFAULT);t->settings.altBackground=false;
 // Moving commands among all positions replaces bands once and cleans them all.
 config.left=(1u<<0)|(1u<<1);config.right=(1u<<2);++config.revision;
 assert(UpdateClassicToolbar(t,frame7,rb7,config)&&rb7->bands.size()==8&&imagesLive==3);
 stableInsert=insertCount;for(int i=0;i<100;i++)assert(UpdateClassicToolbar(t,frame7,rb7,config));assert(rb7->bands.size()==8&&insertCount==stableInsert);
 StopClassicToolbar(t);assert(!t&&rb7->bands.size()==5&&imagesLive==0&&listeners==0);
 // Persisted order is applied within each position; custom colors are exact.
 config={511,0,23};config.order[0]=8;config.order[8]=0;config.customColor=true;config.iconColor=0x00aabbcc;
 assert(UpdateClassicToolbar(t,frame7,rb7,config));middle=t->parts[0].toolbar;
 assert(middle->buttons.front().idCommand==0x7318&&middle->buttons.back().idCommand==0x7310);
 assert(t->parts[0].renderedColor==config.iconColor&&inks.back()==config.iconColor);
 SetClassicToolbarAvailability(t,(1u<<7)|(1u<<8));
 assert(!(middle->buttons.back().fsState&TBSTATE_ENABLED));
 size_t oldInvoked=invoked.size();RebarMessage(rb7,WM_COMMAND,0x7310,(LPARAM)middle,0,(DWORD_PTR)t);assert(invoked.size()==oldInvoked);
 RebarMessage(rb7,WM_COMMAND,0x7318,(LPARAM)middle,0,(DWORD_PTR)t);assert(invoked.back()==FileAction::ViewMode);
 int stable=insertCount;SetClassicToolbarAvailability(t,0);SetClassicToolbarAvailability(t,511);assert(insertCount==stable);
 StopClassicToolbar(t);assert(!t&&imagesLive==0&&listeners==0);
 // A failed third insertion rolls back the first two and leaves no owned bands.
 config={127,1u<<2,21};config.left=(1u<<0)|(1u<<1);
 failAtInsert=insertCount+2;assert(!UpdateClassicToolbar(t,frame7,rb7,config)&&!t&&rb7->bands.size()==5&&imagesLive==0);failAtInsert=-1;
 // A single button preserves the left inset and avoids extra right padding.
 mockDpi=120;config={1,0,21};config.left=1;
 assert(UpdateClassicToolbar(t,frame7,rb7,config)&&rb7->bands.size()==6);
 assert(rb7->bands[0].header==10&&rb7->bands[0].width-rb7->bands[0].minChild==10);
 assert(t->parts[2].toolbar->buttons.size()==1&&!(t->parts[2].toolbar->buttons[0].fsStyle&BTNS_SEP));
 int before=insertCount;for(int i=0;i<100;i++)assert(UpdateClassicToolbar(t,frame7,rb7,config));assert(insertCount==before&&rb7->bands.size()==6);
 config={1,1,22};assert(UpdateClassicToolbar(t,frame7,rb7,config)&&rb7->bands.size()==6);
 assert(rb7->bands[4].child==t->parts[1].toolbar&&rb7->bands[4].header==0&&rb7->bands[4].width==rb7->bands[4].minChild);
 assert(t->parts[1].toolbar->buttons.size()==1&&!(t->parts[1].toolbar->buttons[0].fsStyle&BTNS_SEP));
 // Hosted Back and Forward work across Left, Middle and Right even with no custom commands.
 config={0,0,24};config.travelMask=3;config.travelPos[0]=1;config.travelPos[1]=2;
 assert(UpdateClassicToolbar(t,frame7,rb7,config)&&rb7->bands.size()==7);
 assert(t->parts[0].toolbar->buttons.size()==1&&t->parts[0].toolbar->buttons[0].idCommand==static_cast<int>(commandBase+9));
 assert(t->parts[1].toolbar->buttons.size()==1&&t->parts[1].toolbar->buttons[0].idCommand==static_cast<int>(commandBase+10));
 int beforeRepaint=repaintUpdates;
 SetClassicToolbarAvailability(t,(1u<<9)|(1u<<10));
 assert(repaintUpdates==beforeRepaint+2);
 size_t beforeTravel=invoked.size();
 RebarMessage(rb7,WM_COMMAND,commandBase+9,(LPARAM)t->parts[0].toolbar,0,(DWORD_PTR)t);
 RebarMessage(rb7,WM_COMMAND,commandBase+10,(LPARAM)t->parts[1].toolbar,0,(DWORD_PTR)t);
 assert(invoked.size()==beforeTravel+2&&invoked[beforeTravel]==FileAction::GoBack&&invoked[beforeTravel+1]==FileAction::GoForward);
 // Hosted Left Back interleaves with custom Left commands according to fullOrder.
 config={1,0,25};config.left=1;config.travelMask=1;config.travelPos[0]=0;
 config.fullOrder[0]=9;config.fullOrder[1]=0;
 for(unsigned k=2;k<ToolbarCount;++k)config.fullOrder[k]=static_cast<unsigned char>(k-1);
 config.fullOrder[9]=8;config.fullOrder[10]=10;
 assert(UpdateClassicToolbar(t,frame7,rb7,config)&&t->parts[2].toolbar->buttons.size()==2);
 assert(t->parts[2].toolbar->buttons[0].idCommand==static_cast<int>(commandBase+9)&&t->parts[2].toolbar->buttons[1].idCommand==commandBase);
 StopClassicToolbar(t);assert(!t&&rb7->bands.size()==5&&imagesLive==0);
 // Native TravelBand icons (even on a 32x32 padded canvas) are extracted verbatim rather than falling back to Segoe arrows.
 mockDpi=96;
 auto travelTb=Make(TOOLBARCLASSNAMEW,tr7);
 auto nativeTravelList=new Images{1,32,32,{}};
 auto chevronBmp=new Bitmap{32,32,std::vector<DWORD>(32*32,0)};
 const DWORD chevronPixel=0xffe0e0e0u;
 chevronBmp->pixels[16*32+15]=chevronPixel;
 chevronBmp->pixels[15*32+16]=chevronPixel;
 chevronBmp->pixels[17*32+16]=chevronPixel;
 auto chevronIcon=new Icon{chevronBmp,chevronBmp->pixels};
 nativeTravelList->icons.push_back(chevronIcon);
 travelTb->imgList=nativeTravelList;
 travelTb->buttons.push_back({0,256,TBSTATE_ENABLED,BTNS_BUTTON,0});
 mockBackToolbar=travelTb;
 int beforeFallbackTravel=defaultIcons;
 config={0,0,26};config.travelMask=1;config.travelPos[0]=1;
 assert(UpdateClassicToolbar(t,frame7,rb7,config));
 assert(defaultIcons==beforeFallbackTravel);
 assert(t->parts[0].nativeTravelIcons==(1u<<9)&&t->parts[0].defaultIcons==0);
 assert(t->parts[0].images->icons[0]&&t->parts[0].images->icons[0]->color&&t->parts[0].images->icons[0]->color->w==16);
 bool preservedPixel=false;
 for(DWORD p:t->parts[0].images->icons[0]->pixels)if(p==chevronPixel)preservedPixel=true;
 assert(preservedPixel);
 StopClassicToolbar(t);mockBackToolbar=nullptr;ImageList_Destroy(nativeTravelList);++imagesLive;
 // Custom .msstyles circular Navigation buttons (30x30) keep full size and per-state Normal/Hot/Pressed/Disabled graphics.
 auto msTb=Make(TOOLBARCLASSNAMEW,tr7);
 auto mkSolid=[](DWORD color){
  auto list=new Images{1,30,30,{}};
  auto bmp=new Bitmap{30,30,std::vector<DWORD>(30*30,color)};
  list->icons.push_back(new Icon{bmp,bmp->pixels});
  return list;
 };
 msTb->imgList=mkSolid(0xffe1e1e1u);
 msTb->hotList=mkSolid(0xffffffffu);
 msTb->pressedList=mkSolid(0xffe7e7e7u);
 msTb->disabledList=mkSolid(0xffaaaaaau);
 msTb->buttons.push_back({0,256,TBSTATE_ENABLED,BTNS_BUTTON,0});
 mockBackToolbar=msTb;
 config={0,0,27};config.travelMask=1;config.travelPos[0]=1;
 assert(UpdateClassicToolbar(t,frame7,rb7,config));
 assert(t->parts[0].travelImages&&t->parts[0].travelImageW==30&&t->parts[0].travelImageH==30&&t->parts[0].travelSelfStyled);
 SetClassicToolbarAvailability(t,1u<<9);
 NMCUSTOMDRAW cd{};cd.hdr.hwndFrom=t->parts[0].toolbar;cd.hdr.code=static_cast<UINT>(NM_CUSTOMDRAW);
 cd.dwDrawStage=CDDS_ITEMPREPAINT;cd.dwItemSpec=commandBase+9;cd.hdc=reinterpret_cast<HDC>(1);cd.rc={0,0,35,32};
 themeButtonDraws=0;
 cd.uItemState=0;assert(RebarMessage(rb7,WM_NOTIFY,0,(LPARAM)&cd,0,(DWORD_PTR)t)==CDRF_SKIPDEFAULT&&drawnTravelIndex==t->parts[0].travelStateIndex[0][0]);
 cd.uItemState=CDIS_HOT;assert(RebarMessage(rb7,WM_NOTIFY,0,(LPARAM)&cd,0,(DWORD_PTR)t)==CDRF_SKIPDEFAULT&&drawnTravelIndex==t->parts[0].travelStateIndex[0][1]);
 cd.uItemState=CDIS_SELECTED;assert(RebarMessage(rb7,WM_NOTIFY,0,(LPARAM)&cd,0,(DWORD_PTR)t)==CDRF_SKIPDEFAULT&&drawnTravelIndex==t->parts[0].travelStateIndex[0][2]);
 cd.uItemState=CDIS_DISABLED;assert(RebarMessage(rb7,WM_NOTIFY,0,(LPARAM)&cd,0,(DWORD_PTR)t)==CDRF_SKIPDEFAULT&&drawnTravelIndex==t->parts[0].travelStateIndex[0][3]);
 assert(themeButtonDraws==0);
 StopClassicToolbar(t);mockBackToolbar=nullptr;
 ImageList_Destroy(msTb->imgList);ImageList_Destroy(msTb->hotList);ImageList_Destroy(msTb->pressedList);ImageList_Destroy(msTb->disabledList);imagesLive+=4;
 // Custom .msstyles per-state Toolbar text colors style Hot/Pressed/Disabled built-in command icons while custom .ico keeps normal ink.
 mockToolbarThemeDefined=true;
 mockThemeColors[TS_NORMAL]=0x00ebdbb2u;
 mockThemeColors[TS_HOT]=0x002199d7u;
 mockThemeColors[TS_PRESSED]=0x0033aaffu;
 mockThemeColors[TS_DISABLED]=0x008499a8u;
 mockDrawnBg=0x002b2f35u;
 config={3,0,28}; // Copy (0, custom .ico) and Paste (1, built-in DefaultIcon).
 assert(UpdateClassicToolbar(t,frame7,rb7,config));
 SetClassicToolbarAvailability(t,3);
 NMCUSTOMDRAW stCd{};stCd.hdr.hwndFrom=t->parts[0].toolbar;stCd.hdr.code=static_cast<UINT>(NM_CUSTOMDRAW);
 stCd.dwDrawStage=CDDS_ITEMPREPAINT;stCd.dwItemSpec=commandBase+1;stCd.hdc=reinterpret_cast<HDC>(1);stCd.rc={0,0,35,32};
 fades=0;themeButtonDraws=0;
 stCd.uItemState=CDIS_HOT;
 assert(RebarMessage(rb7,WM_NOTIFY,0,(LPARAM)&stCd,0,(DWORD_PTR)t)==CDRF_SKIPDEFAULT&&themeButtonDraws==1);
 assert(t->parts[0].stateCache[0].valid&&t->parts[0].stateCache[0].color==mockThemeColors[TS_HOT]);
 stCd.uItemState=CDIS_SELECTED;
 assert(RebarMessage(rb7,WM_NOTIFY,0,(LPARAM)&stCd,0,(DWORD_PTR)t)==CDRF_SKIPDEFAULT&&themeButtonDraws==2);
 assert(t->parts[0].stateCache[1].valid&&t->parts[0].stateCache[1].color==mockThemeColors[TS_PRESSED]);
 stCd.uItemState=CDIS_DISABLED;
 assert(RebarMessage(rb7,WM_NOTIFY,0,(LPARAM)&stCd,0,(DWORD_PTR)t)==CDRF_SKIPDEFAULT&&fades==0);
 assert(t->parts[0].stateCache[2].valid&&t->parts[0].stateCache[2].color==mockThemeColors[TS_DISABLED]);
 // Command toolbars align vertically with Explorer's TravelBand/Address bar center.
 WINDOWPOS wp{t->parts[0].toolbar,nullptr,10,4,150,32,0};
 t->parts[0].toolbar->subclass(t->parts[0].toolbar,WM_WINDOWPOSCHANGING,0,reinterpret_cast<LPARAM>(&wp),t->parts[0].toolbar->id,t->parts[0].toolbar->data);
 assert(wp.y==5);
 // Custom .ico (action 0) keeps DrawFadedCommand when disabled, native draw on hot, and centered pressed draw without altBackground.
 stCd.dwItemSpec=commandBase;stCd.uItemState=CDIS_HOT;
 assert(RebarMessage(rb7,WM_NOTIFY,0,(LPARAM)&stCd,0,(DWORD_PTR)t)==0);
 stCd.uItemState=CDIS_SELECTED;
 assert(RebarMessage(rb7,WM_NOTIFY,0,(LPARAM)&stCd,0,(DWORD_PTR)t)==CDRF_SKIPDEFAULT&&themeButtonDraws==3);
 stCd.uItemState=CDIS_DISABLED;
 assert(RebarMessage(rb7,WM_NOTIFY,0,(LPARAM)&stCd,0,(DWORD_PTR)t)==CDRF_SKIPDEFAULT&&fades==1);
 mockToolbarThemeDefined=false;mockDrawnBg=CLR_INVALID;
 StopClassicToolbar(t);assert(!t&&imagesLive==0);
 // Space container only in Middle still mounts a band and renders as blank non-interactive button.
 config={0,0,29};config.spacerEnabled=1;
 assert(UpdateClassicToolbar(t,frame7,rb7,config));
 assert(t&&t->parts[0].toolbar&&t->parts[0].toolbar->buttons.size()==1);
 auto spacerBtn=t->parts[0].toolbar->buttons[0];
 assert(spacerBtn.idCommand==static_cast<int>(spacerCommandBase)&&spacerBtn.iBitmap==-2&&spacerBtn.fsState==0&&spacerBtn.iString==-1&&!(spacerBtn.fsStyle&BTNS_SEP));
 NMCUSTOMDRAW spCd{};spCd.hdr.hwndFrom=t->parts[0].toolbar;spCd.hdr.code=static_cast<UINT>(NM_CUSTOMDRAW);
 spCd.dwDrawStage=CDDS_ITEMPREPAINT;spCd.dwItemSpec=spacerCommandBase;spCd.hdc=reinterpret_cast<HDC>(1);
 assert(RebarMessage(rb7,WM_NOTIFY,0,(LPARAM)&spCd,0,(DWORD_PTR)t)==CDRF_SKIPDEFAULT);
 invoked.clear();
 assert(RebarMessage(rb7,WM_COMMAND,spacerCommandBase,(LPARAM)t->parts[0].toolbar,0,(DWORD_PTR)t)==0&&invoked.empty());
 StopClassicToolbar(t);
 // Interleaved Space container before Copy in Middle respects layoutOrder.
 config={1,0,30};config.spacerEnabled=1;config.layoutOrder[0]=11;config.layoutOrder[1]=0;
 unsigned char fillIdx=2;
 for(unsigned k=1;k<LayoutOrderCount;++k)if(k!=11)config.layoutOrder[fillIdx++]=static_cast<unsigned char>(k);
 assert(UpdateClassicToolbar(t,frame7,rb7,config));
 assert(t->parts[0].toolbar->buttons.size()==2&&t->parts[0].toolbar->buttons[0].idCommand==static_cast<int>(spacerCommandBase)&&t->parts[0].toolbar->buttons[1].idCommand==static_cast<int>(commandBase));
 StopClassicToolbar(t);assert(!t&&imagesLive==0);
 // Responsive Option 2: narrow ReBar collapses Space containers first, then tightens Address/Search minimums, and restores on widen or stop.
 auto frame8=Make(L"CabinetWClass");auto rb8=Make(REBARCLASSNAMEW,frame8);rb8->dynamicMaxSize=true;
 auto tr8=Make(L"TravelBand",rb8),up8=Make(L"UpBand",rb8),ad8=Make(L"Address Band Root",rb8),se8=Make(L"UniversalSearchBand",rb8);
 rb8->bands={{tr8,1,70,0,70,false},{up8,2,28,0,28,false},{ad8,3,220,0,220,false},{se8,4,180,0,180,false}};
 rb8->clientWidth=900;
 config={1,0,31};config.spacerEnabled=1; // 1 custom btn (35) + 1 space (35) = 70; total = 70+28+220+180+70 = 568.
 assert(UpdateClassicToolbar(t,frame8,rb8,config));
 assert((t->collapsedSpacers&1)==0 && rb8->bands[3].minChild==220 && rb8->bands[4].minChild==180);
 rb8->clientWidth=545; // Tight enough to collapse the 1 space container without touching Address/Search.
 RebarMessage(rb8,WM_SIZE,0,0,0,(DWORD_PTR)t);
 assert((t->collapsedSpacers&1)==1 && (t->parts[0].toolbar->buttons[1].fsState&TBSTATE_HIDDEN));
 assert(rb8->bands[3].minChild==220 && rb8->bands[4].minChild==180);
 rb8->clientWidth=360; // Still tighter: Address and Search minimums tighten below 220/180 while staying >= 48 floor.
 RebarMessage(rb8,WM_SIZE,0,0,0,(DWORD_PTR)t);
 assert(rb8->bands[3].minChild<220 && rb8->bands[4].minChild<180 && rb8->bands[3].minChild>=48 && rb8->bands[4].minChild>=48);
 rb8->clientWidth=900; // Widening restores both the spacer and original Address/Search minimums.
 RebarMessage(rb8,WM_SIZE,0,0,0,(DWORD_PTR)t);
 assert((t->collapsedSpacers&1)==0 && !(t->parts[0].toolbar->buttons[1].fsState&TBSTATE_HIDDEN));
 assert(rb8->bands[3].minChild==220 && rb8->bands[4].minChild==180);
 rb8->clientWidth=360;
 RebarMessage(rb8,WM_SIZE,0,0,0,(DWORD_PTR)t);
 StopClassicToolbar(t);
 assert(!t&&imagesLive==0&&rb8->bands[2].minChild==220&&rb8->bands[3].minChild==180);
 // Combined Address band toolbar ([Previous Locations 202, Refresh 102, Go 100]) hides only 100..102 while keeping 202 visible, and handles edit-mode toggles cleanly.
 auto adProgress=Make(L"msctls_progress32",ad8);
 auto bcParent=Make(L"Breadcrumb Parent",adProgress);auto bcTb=Make(TOOLBARCLASSNAMEW,bcParent);bcTb->buttons.push_back({0,102,TBSTATE_ENABLED,0,0});
 auto addrBandTb=Make(TOOLBARCLASSNAMEW,adProgress);
 addrBandTb->buttons.push_back({3,202,TBSTATE_ENABLED,0,0});
 addrBandTb->buttons.push_back({2,102,TBSTATE_ENABLED,0,0});
 addrBandTb->buttons.push_back({1,100,TBSTATE_ENABLED|TBSTATE_HIDDEN,0,0});
 config={1u<<5,0,32}; // Custom Refresh enabled.
 assert(UpdateClassicToolbar(t,frame8,rb8,config));
 assert(addrBandTb->visible && bcTb->visible && t->addressRefresh==addrBandTb && t->addressRefreshSubclassed);
 assert(!(addrBandTb->buttons[0].fsState&TBSTATE_HIDDEN)); // Previous Locations (202) remains visible.
 assert((addrBandTb->buttons[1].fsState&TBSTATE_HIDDEN) && (addrBandTb->buttons[2].fsState&TBSTATE_HIDDEN));
 assert(t->addressRefreshWantedMask==(1u<<2));
 // Simulated Explorer switch into edit mode: hides 202 and attempts to show Go (100).
 assert(addrBandTb->subclass(addrBandTb,TB_HIDEBUTTON,102,1,addrBandTb->id,addrBandTb->data)==TRUE);
 assert(addrBandTb->subclass(addrBandTb,TB_HIDEBUTTON,100,0,addrBandTb->id,addrBandTb->data)==TRUE);
 assert(addrBandTb->buttons[2].fsState&TBSTATE_HIDDEN);
 assert(addrBandTb->subclass(addrBandTb,TB_HIDEBUTTON,202,1,addrBandTb->id,addrBandTb->data)==TRUE);
 assert(!addrBandTb->visible);
 SIZE maxSz{35,28};
 assert(addrBandTb->subclass(addrBandTb,TB_GETMAXSIZE,0,reinterpret_cast<LPARAM>(&maxSz),addrBandTb->id,addrBandTb->data)==TRUE && maxSz.cx==0 && maxSz.cy==0);
 // Returning from edit mode unhides 202; toolbar becomes visible again while 100..102 remain suppressed.
 assert(addrBandTb->subclass(addrBandTb,TB_HIDEBUTTON,202,0,addrBandTb->id,addrBandTb->data)==TRUE);
 assert(addrBandTb->visible && !(addrBandTb->buttons[0].fsState&TBSTATE_HIDDEN) && (addrBandTb->buttons[2].fsState&TBSTATE_HIDDEN));
 assert(addrBandTb->subclass(addrBandTb,TB_SETSTATE,102,TBSTATE_ENABLED,addrBandTb->id,addrBandTb->data)==1);
 assert(addrBandTb->buttons[1].fsState&TBSTATE_HIDDEN);
 StopClassicToolbar(t);
 assert(!t&&addrBandTb->visible&&!addrBandTb->subclass&&!(addrBandTb->buttons[1].fsState&TBSTATE_HIDDEN)&&!(addrBandTb->buttons[2].fsState&TBSTATE_HIDDEN)&&imagesLive==0);
 // Dedicated Refresh-only toolbar is also hidden cleanly and restored on stop.
 auto refOnlyTb=Make(TOOLBARCLASSNAMEW,adProgress);refOnlyTb->buttons.push_back({2,102,TBSTATE_ENABLED,0,0});
 addrBandTb->buttons.clear();
 config={1u<<5,0,33};
 assert(UpdateClassicToolbar(t,frame8,rb8,config));
 assert(!refOnlyTb->visible&&t->addressRefresh==refOnlyTb&&t->addressRefreshSubclassed);
 SIZE maxSzOnly{35,28};
 assert(refOnlyTb->subclass(refOnlyTb,TB_GETMAXSIZE,0,reinterpret_cast<LPARAM>(&maxSzOnly),refOnlyTb->id,refOnlyTb->data)==TRUE && maxSzOnly.cx==0 && maxSzOnly.cy==0);
 WINDOWPOS showRef{refOnlyTb,nullptr,0,0,28,28,SWP_SHOWWINDOW};
 refOnlyTb->subclass(refOnlyTb,WM_WINDOWPOSCHANGING,0,reinterpret_cast<LPARAM>(&showRef),refOnlyTb->id,refOnlyTb->data);
 assert((showRef.flags&SWP_HIDEWINDOW)&&!(showRef.flags&SWP_SHOWWINDOW)&&showRef.cx==0&&showRef.cy==0);
 StopClassicToolbar(t);
 assert(!t&&refOnlyTb->visible&&!refOnlyTb->subclass&&!(refOnlyTb->buttons[0].fsState&TBSTATE_HIDDEN)&&imagesLive==0);
 // UpBand button icon is tinted to match active command icon color (custom color, default/theme color, and cleanup).
 auto upTb=Make(TOOLBARCLASSNAMEW,up8);
 upTb->buttons.push_back({0,256,TBSTATE_ENABLED,0,0});
 upTb->imgList=new Images{1,16,16,{new Icon{new Bitmap{16,16,std::vector<DWORD>(256,0xffffffffu)},std::vector<DWORD>(256,0xffffffffu)}}};++imagesLive;
 config={1u<<1,0,34};config.customColor=true;config.iconColor=0x004488ccu;
 assert(UpdateClassicToolbar(t,frame8,rb8,config));
 assert(t->upBand==up8 && t->upToolbar==upTb && t->upBandSubclassed && t->upHasSource);
 NMCUSTOMDRAW upCd{};upCd.hdr.hwndFrom=upTb;upCd.hdr.code=static_cast<UINT>(NM_CUSTOMDRAW);
 upCd.dwDrawStage=CDDS_PREPAINT;
 assert(up8->subclass(up8,WM_NOTIFY,0,reinterpret_cast<LPARAM>(&upCd),up8->id,up8->data)==CDRF_NOTIFYITEMDRAW);
 upCd.dwDrawStage=CDDS_ITEMPREPAINT;upCd.dwItemSpec=256;upCd.hdc=reinterpret_cast<HDC>(1);upCd.rc={0,0,33,33};upCd.uItemState=0;
 drawnTravelList=nullptr;travelDraws=0;
 assert(up8->subclass(up8,WM_NOTIFY,0,reinterpret_cast<LPARAM>(&upCd),up8->id,up8->data)==CDRF_SKIPDEFAULT);
 assert(travelDraws==1 && drawnTravelList && drawnTravelList==t->upStateImages[0] && t->upStateColors[0]==0x004488ccu);
 assert(!drawnTravelList->icons.empty() && (drawnTravelList->icons[0]->pixels[0]&0x00ffffffu)==((0xccu<<16)|(0x88u<<8)|0x44u));
 upCd.uItemState=CDIS_DISABLED;fades=0;
 assert(up8->subclass(up8,WM_NOTIFY,0,reinterpret_cast<LPARAM>(&upCd),up8->id,up8->data)==CDRF_SKIPDEFAULT && fades==1);
 StopClassicToolbar(t);
 assert(!t&&!up8->subclass&&imagesLive==1);
 ImageList_Destroy(upTb->imgList);imagesLive=0;
 // Dark custom-theme disabled Back/Forward (e.g. Matte.msstyles) and zero-alpha black mask fallbacks stay readable.
 auto darkTravelTb=Make(TOOLBARCLASSNAMEW,tr7);
 auto mkArrow=[](DWORD pixel, int w, int h){
  auto list=new Images{2,w,h,{}};
  for(int k=0;k<2;++k){
   std::vector<DWORD> px(static_cast<size_t>(w)*h, 0);
   if(pixel!=0){for(int y=4;y<12;++y)for(int x=4;x<12;++x)px[static_cast<size_t>(y)*w+x]=pixel;}
   list->icons.push_back(new Icon{new Bitmap{w,h,px},px});
  }
  return list;
 };
 darkTravelTb->imgList=mkArrow(0xff5d5148u,16,16); // Dark slate glyph (BGRA for Matte normal #48515d)
 darkTravelTb->hotList=mkArrow(0xfff0f0f0u,16,16);
 darkTravelTb->pressedList=mkArrow(0xffffffffu,16,16);
 darkTravelTb->disabledList=new Images{2,16,16,{
  new Icon{new Bitmap{16,16,std::vector<DWORD>(256,0xff342e24u)},std::vector<DWORD>(256,0xff342e24u)}, // Dark #242e34 Matte disabled
  new Icon{new Bitmap{16,16,std::vector<DWORD>(256,0u)},std::vector<DWORD>(256,0u)} // Zero-alpha/zero-RGB fallback -> rejected cleanly
 }};
 darkTravelTb->buttons.push_back({0,256,TBSTATE_ENABLED,BTNS_BUTTON,0});
 darkTravelTb->buttons.push_back({1,257,TBSTATE_ENABLED,BTNS_BUTTON,0});
 mockBackToolbar=darkTravelTb;
 mockBackgroundAvailable=true;mockBackground=0x00322b23u;
 mockDrawnBg=0x00322b23u;
 mockToolbarThemeDefined=true;
 mockThemeColors[TS_NORMAL]=0x00ebdbb2u;
 mockThemeColors[TS_DISABLED]=0x008499a8u;
 config={0,0,35};config.travelMask=3;config.travelPos[0]=2;config.travelPos[1]=2;
 assert(UpdateClassicToolbar(t,frame8,rb8,config));
 assert(!t->parts[1].travelSelfStyled);
 assert(t->parts[1].travelStateIndex[1][3]==-1); // Zero-alpha/zero-RGB mask fallback must not pollute travel images.
 SetClassicToolbarAvailability(t,0);
 NMCUSTOMDRAW dtCd{};dtCd.hdr.hwndFrom=t->parts[1].toolbar;dtCd.hdr.code=static_cast<UINT>(NM_CUSTOMDRAW);
 dtCd.dwDrawStage=CDDS_ITEMPREPAINT;dtCd.dwItemSpec=commandBase+9;dtCd.hdc=reinterpret_cast<HDC>(1);dtCd.rc={0,0,35,32};dtCd.uItemState=CDIS_DISABLED;
 fades=0;travelDraws=0;drawnTravelList=nullptr;
 assert(RebarMessage(rb8,WM_NOTIFY,0,reinterpret_cast<LPARAM>(&dtCd),0,reinterpret_cast<DWORD_PTR>(t))==CDRF_SKIPDEFAULT);
 assert(fades==0 && travelDraws==1 && t->parts[1].travelDisabledImages && drawnTravelList==t->parts[1].travelDisabledImages);
 // Without TS_DISABLED in theme, disabled arrow renders faded using contrast-safe ink rather than black.
 mockToolbarThemeDefined=false;
 fades=0;travelDraws=0;
 assert(RebarMessage(rb8,WM_NOTIFY,0,reinterpret_cast<LPARAM>(&dtCd),0,reinterpret_cast<DWORD_PTR>(t))==CDRF_SKIPDEFAULT);
 assert(fades==1 && lastFade.himl==t->parts[1].travelDisabledImages);
 // Custom color disabled also renders faded normal glyph rather than opaque native disabled list.
 config={0,0,36};config.travelMask=3;config.travelPos[0]=2;config.travelPos[1]=2;config.customColor=true;config.iconColor=0x00ffaa44u;
 assert(UpdateClassicToolbar(t,frame8,rb8,config));
 SetClassicToolbarAvailability(t,0);
 dtCd.hdr.hwndFrom=t->parts[1].toolbar;
 fades=0;
 assert(RebarMessage(rb8,WM_NOTIFY,0,reinterpret_cast<LPARAM>(&dtCd),0,reinterpret_cast<DWORD_PTR>(t))==CDRF_SKIPDEFAULT);
 assert(fades==1 && lastFade.himl==t->parts[1].travelImages);
 // RB_DELETEBAND triggering WM_SIZE during StopClassicToolbar must not re-attach UpBand or AddressRefresh.
 triggerRebarSizeOnDelete=true;
 config={1u<<5,0,37};
 assert(UpdateClassicToolbar(t,frame8,rb8,config));
 StopClassicToolbar(t);
 triggerRebarSizeOnDelete=false;
 assert(!t&&!up8->subclass&&!refOnlyTb->subclass);
 mockBackToolbar=nullptr;mockBackgroundAvailable=false;mockBackground=0;mockDrawnBg=CLR_INVALID;mockToolbarThemeDefined=false;
 ImageList_Destroy(darkTravelTb->imgList);ImageList_Destroy(darkTravelTb->hotList);
 ImageList_Destroy(darkTravelTb->pressedList);ImageList_Destroy(darkTravelTb->disabledList);imagesLive=0;
 puts("PASS smaller right spacing, preserved left inset, DPI scaling, space containers, responsive overflow, and safe cleanup");
}
