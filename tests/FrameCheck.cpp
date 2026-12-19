#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <memory>
#include <string>
#include <vector>

#define CALLBACK
#define TRUE 1
#define FALSE 0
using BOOL=int;using LONG=long;using DWORD=unsigned;using UINT=unsigned;using ULONG_PTR=uintptr_t;
using UINT_PTR=uintptr_t;using DWORD_PTR=uintptr_t;using WPARAM=uintptr_t;using LPARAM=intptr_t;using LRESULT=intptr_t;
using LONG_PTR=intptr_t;using ULONGLONG=uint64_t;using HANDLE=void*;
struct Window;struct Hook;using HWND=Window*;using HWINEVENTHOOK=Hook*;
using Subclass=LRESULT(*)(HWND,UINT,WPARAM,LPARAM,UINT_PTR,DWORD_PTR);
using EventProc=void(*)(HWINEVENTHOOK,DWORD,HWND,LONG,LONG,DWORD,DWORD);
constexpr UINT WM_TIMER=0x113,WM_NCDESTROY=0x82,WM_WINDOWPOSCHANGED=0x47,WM_SIZE=0x5,WM_THEMECHANGED=0x31a,WM_SETTINGCHANGE=0x1a,WM_ACTIVATE=0x6,WM_SETFOCUS=0x7;
constexpr DWORD EVENT_OBJECT_CREATE=0x8000,EVENT_OBJECT_SHOW=0x8002,EVENT_OBJECT_REORDER=0x8004,EVENT_OBJECT_FOCUS=0x8005,EVENT_OBJECT_SELECTION=0x8006,EVENT_OBJECT_SELECTIONWITHIN=0x8009,EVENT_OBJECT_STATECHANGE=0x800a;
constexpr int OBJID_WINDOW=0,OBJID_CLIENT=-4,CHILDID_SELF=0,GA_ROOT=2,GWL_STYLE=-16;
constexpr int WINEVENT_OUTOFCONTEXT=0;constexpr LONG_PTR WS_VISIBLE=0x10000000;
constexpr UINT SWP_FRAMECHANGED=0x20,SWP_SHOWWINDOW=0x40,WA_INACTIVE=0;
struct WINDOWPOS {HWND hwnd{},hwndInsertAfter{};int x{},y{},cx{},cy{};UINT flags{};};
constexpr UINT RB_GETBANDCOUNT=1,RB_GETBANDINFOW=2,RB_SHOWBAND=3;
constexpr DWORD RBBIM_CHILD=1,RBBIM_STYLE=2,RBBS_HIDDEN=8;
struct REBARBANDINFOW {unsigned cbSize{},fMask{},fStyle{};HWND hwndChild{};};
struct Window {
    std::wstring name; HWND parent=nullptr;std::vector<HWND> children,bands;
    LONG_PTR style=WS_VISIBLE;bool alive=true,hidden=false;
    Subclass subclass=nullptr;UINT_PTR subclassId=0,timer=0;DWORD_PTR data=0;UINT period=0;
    ULONG_PTR property=0;
};
struct Hook {EventProc proc;bool active=true;};
struct Posted {HWND h;UINT msg;WPARAM w;LPARAM l;};
std::vector<std::unique_ptr<Window>> allWindows;std::vector<std::unique_ptr<Hook>> allHooks;std::vector<Posted> queue;
DWORD simulatedOptions=1;ULONGLONG timeNow=1000;bool hookFailure=false;int hideCalls=0;
constexpr DWORD HideUp=1,HideSearch=16,FileToolbarFlag=64,CaptionLeftFlag=128,HideAddress=256,HideBack=512,HideForward=1024,HideHistory=2048,TravelReorder=4096,TallNavBarFlag=8192,DetailsBottomFlag=16384,NavGlassFlag=32768;LONG locks=0;
constexpr const wchar_t *TOOLBARCLASSNAMEW=L"ToolbarWindow32";
HWND Make(const wchar_t*name,HWND parent=nullptr){auto p=std::make_unique<Window>();p->name=name;p->parent=parent;auto h=p.get();allWindows.push_back(std::move(p));if(parent)parent->children.push_back(h);return h;}
UINT RegisterWindowMessageW(const wchar_t*){return 0xc371;}
int GetClassNameW(HWND h,wchar_t*s,int len){if(!h)return 0;wcsncpy(s,h->name.c_str(),len);s[len-1]=0;return int(wcslen(s));}
HWND GetAncestor(HWND h,int){if(!h)return nullptr;while(h->parent)h=h->parent;return h;}
HWND GetParent(HWND h){return h?h->parent:nullptr;}
LONG_PTR GetWindowLongPtrW(HWND h,int){return h?h->style:0;}
BOOL IsWindow(HWND h){return h&&h->alive;}
BOOL IsWindowVisible(HWND h){return h && h->alive && (h->style&WS_VISIBLE);}
using HRESULT=int;
constexpr HRESULT S_OK=0,E_ACCESSDENIED=-1;
#define FAILED(x) ((x)<0)
#define SUCCEEDED(x) ((x)>=0)
#define MB_OK 0
#define MB_ICONINFORMATION 0
int warnings=0;
int MessageBoxW(HWND,const wchar_t*,const wchar_t*,int){warnings++;return 0;}
template<class T> struct ComPtr { T*p=nullptr;T**GetAddressOf(){return &p;}T*Get()const{return p;}T*operator->()const{return p;}operator bool()const{return p!=nullptr;}ComPtr&operator=(T*v){p=v;return *this;}void Reset(){p=nullptr;} };
struct IShellView{HWND window;HRESULT GetWindow(HWND*out){*out=window;return S_OK;}};
void (*onBrowserQuery)()=nullptr;
struct IShellBrowser{IShellView*view;HRESULT QueryActiveShellView(IShellView**out){if(onBrowserQuery){auto f=onBrowserQuery;onBrowserQuery=nullptr;f();}*out=view;return view?S_OK:E_ACCESSDENIED;}};
HWND queryFrame=nullptr;IShellBrowser *queryBrowser=nullptr;
DWORD GetWindowThreadProcessId(HWND,DWORD*p){*p=45;return 9;}
DWORD GetCurrentThreadId(){return 9;}DWORD GetCurrentProcessId(){return 45;}
ULONGLONG GetTickCount64(){return timeNow;}
LONG InterlockedIncrement(LONG*p){return ++*p;}LONG InterlockedDecrement(LONG*p){return --*p;}
BOOL SetPropW(HWND h,const wchar_t*name,HANDLE p){if(name&&wcscmp(name,L"TharaThemeExplorer.Navigation.1")==0)h->property=reinterpret_cast<ULONG_PTR>(p);return TRUE;}
HANDLE RemovePropW(HWND h,const wchar_t*name){if(name&&wcscmp(name,L"TharaThemeExplorer.Navigation.1")==0)h->property=0;return nullptr;}
BOOL GetWindowSubclass(HWND h,Subclass f,UINT_PTR id,DWORD_PTR*p){if(!h||h->subclass!=f||h->subclassId!=id)return FALSE;*p=h->data;return TRUE;}
BOOL SetWindowSubclass(HWND h,Subclass f,UINT_PTR id,DWORD_PTR data){h->subclass=f;h->subclassId=id;h->data=data;return TRUE;}
BOOL RemoveWindowSubclass(HWND h,Subclass f,UINT_PTR id){if(h&&h->subclass==f&&h->subclassId==id){h->subclass=nullptr;h->data=0;return TRUE;}return FALSE;}
UINT_PTR SetTimer(HWND h,UINT_PTR id,UINT ms,void*){h->timer=id;h->period=ms;return id;}
BOOL KillTimer(HWND h,UINT_PTR id){if(h&&h->timer==id){h->timer=0;h->period=0;}return TRUE;}
HWINEVENTHOOK SetWinEventHook(DWORD,DWORD,void*,EventProc f,DWORD,DWORD,DWORD){if(hookFailure)return nullptr;auto p=std::make_unique<Hook>();p->proc=f;auto h=p.get();allHooks.push_back(std::move(p));return h;}
BOOL UnhookWinEvent(HWINEVENTHOOK h){if(h)h->active=false;return TRUE;}
BOOL PostMessageW(HWND h,UINT msg,WPARAM w,LPARAM l){queue.push_back({h,msg,w,l});return TRUE;}
void (*onDefSubclass)(HWND,UINT)=nullptr;
LRESULT DefSubclassProc(HWND h,UINT m,WPARAM,LPARAM){if(onDefSubclass)onDefSubclass(h,m);return 0;}
LRESULT SendMessageW(HWND h,UINT msg,WPARAM w,LPARAM l){
 if(h->subclass)return h->subclass(h,msg,w,l,h->subclassId,h->data);
 if(msg==RB_GETBANDCOUNT)return h->bands.size();
 if(msg==RB_GETBANDINFOW){if(w>=h->bands.size())return 0;auto i=(REBARBANDINFOW*)l;if(i->fMask==RBBIM_CHILD)i->hwndChild=h->bands[w];else i->fStyle=h->bands[w]->hidden?RBBS_HIDDEN:0;return 1;}
 if(msg==RB_SHOWBAND){if(w>=h->bands.size())return 0;h->bands[w]->hidden=l==0;++hideCalls;return 1;}
 return 0;
}
HWND FindWindowExW(HWND parent,HWND,const wchar_t*name,const wchar_t*){if(!parent)return nullptr;for(auto c:parent->children)if(c->alive&&c->name==name)return c;return nullptr;}
using EnumProc=BOOL(*)(HWND,LPARAM);
bool EnumOne(HWND h,EnumProc f,LPARAM p){for(auto c:h->children){if(!f(c,p)||!EnumOne(c,f,p))return false;}return true;}
BOOL EnumChildWindows(HWND h,EnumProc f,LPARAM p){return EnumOne(h,f,p);}
void Pump(){int guard=0;while(!queue.empty()){assert(++guard<50);auto e=queue.front();queue.erase(queue.begin());if(e.h->alive)SendMessageW(e.h,e.msg,e.w,e.l);}}
void Event(HWINEVENTHOOK h,DWORD type,HWND target,LONG obj=OBJID_WINDOW,LONG child=CHILDID_SELF){if(h&&h->active)h->proc(h,type,target,obj,child,9,0);}
void Tick(HWND frame,int elapsed){timeNow+=elapsed;if(frame->timer)SendMessageW(frame,WM_TIMER,frame->timer,0);Pump();}
namespace TharaNav {
enum class FileAction {Copy,Paste,Cut,Delete,Rename,Refresh,NewFolder,Selection,ViewMode};struct SelectionCycle{};
void RunFileAction(HWND,FileAction,SelectionCycle* = nullptr);
int executed=0;IShellBrowser*lastBrowser=nullptr;
HRESULT ExecuteFileAction(IShellBrowser*browser,HWND,FileAction,SelectionCycle*){executed++;lastBrowser=browser;return S_OK;}
int stateQueries=0,stateUpdates=0;DWORD simulatedState=0,lastAvailable=0;
DWORD QueryFileActionState(IShellBrowser*,HWND,DWORD requested){++stateQueries;return simulatedState&requested;}
struct ToolbarSettings{DWORD enabled=0x5f,right=0,revision=0;bool altBackground=false;DWORD left=0;bool operator!=(const ToolbarSettings&o)const{return enabled!=o.enabled||right!=o.right||revision!=o.revision||altBackground!=o.altBackground||left!=o.left;}};
#include "RetryGateImpl.inc"
ToolbarSettings simulatedToolbarSettings;
ToolbarSettings ReadToolbarSettings(){return simulatedToolbarSettings;}
struct ClassicToolbar{};int starts=0,stops=0,failedAttempts=0,abandons=0;bool induceReentrantFailure=false,failStop=false;
void SetClassicToolbarAvailability(ClassicToolbar*,DWORD state){++stateUpdates;lastAvailable=state;}
void RequestFrameUpdate(HWND);
bool UpdateClassicToolbar(ClassicToolbar*&t,HWND frame,HWND,const ToolbarSettings&){
 if(induceReentrantFailure){++failedAttempts;RequestFrameUpdate(frame);return false;}
 if(!t){t=new ClassicToolbar;starts++;}return true;}
void StopClassicToolbar(ClassicToolbar*&t){if(t&&!failStop){delete t;t=nullptr;stops++;}}
void AbandonClassicToolbar(ClassicToolbar*&t){if(t){delete t;t=nullptr;abandons++;}}
bool IsClass(HWND,const wchar_t*);
struct ClassicBand {HWND rebar{},up{};bool searchBand=false,addressBand=false,changed{};int FindIndex()const;bool Apply(bool);void Restore();};
bool simulatedTravelAvailable=true;
DWORD ReadTravelOrder(){return 0x020100u;}
struct ClassicTravelControls {DWORD Apply(HWND,DWORD flags,DWORD){return simulatedTravelAvailable ? flags&(HideBack|HideForward|HideHistory|TravelReorder) : 0;}bool Restore(){return true;}};
struct ClassicTallNav {bool Update(HWND,HWND,bool en,bool = false){return en;}void Restore(){}};
struct ClassicNavGlass {bool Update(HWND,HWND,bool en){return en;}void Restore(){}};
struct DetailsPaneBottom {static void EnsureInstalled(){}};
bool simulatedModernLayout=false;
bool IsModernExplorerLayout(){return simulatedModernLayout;}
struct Modern{};bool simulatedModernEnabled=false;DWORD simulatedModernFlags=0;
Modern* AttachModern(HWND){return simulatedModernEnabled?new Modern:nullptr;}
void ApplyModern(Modern*m,DWORD flags){if(m)simulatedModernFlags=flags;}
DWORD ModernApplied(Modern*m){return m?simulatedModernFlags:0;}
void DetachModern(Modern*m){delete m;}
int captionRestores=0;bool simulatedCaptionApplied=true;
struct CaptionPlacement {bool active=false;bool Update(HWND h,bool enabled){if(!enabled)return Restore();if(!IsWindowVisible(h))return false;active=simulatedCaptionApplied;return active;}bool Restore(){if(active)++captionRestores;active=false;return true;}void Abandon(){active=false;}};
DWORD simulatedTravelHide=0,simulatedTravelAvailableMask=0;
DWORD TravelHideFlags(){return simulatedTravelHide;}
DWORD TravelButtonAvailability(HWND,const ToolbarSettings&){return simulatedTravelAvailableMask;}
struct ViewEvents{};
static void SyncViewEvents(ViewEvents*&,HWND,IShellBrowser*){}
static void DetachViewEvents(ViewEvents*&){}
constexpr wchar_t statusProp[]=L"TharaThemeExplorer.Navigation.1";
#include "BandImplementation.inc"
#include "FrameImplementation.inc"
}
void RemoveBrowserDuringQuery(){auto f=reinterpret_cast<TharaNav::Frame*>(queryFrame->data);f->RemoveBrowser(queryBrowser);TharaNav::RequestFrameUpdate(queryFrame);}
int main(){
 using namespace TharaNav;
 auto frame=Make(L"CabinetWClass");frame->style=0;auto worker=Make(L"WorkerW",frame);auto bar=Make(L"ReBarWindow32",worker);
 auto up=Make(L"UpBand",bar);bar->bands.push_back(up);Attach(frame,nullptr);
 assert(up->hidden && frame->period==1200 && hideCalls==1 && locks==1);
 auto frame2=Make(L"CabinetWClass");auto w2=Make(L"WorkerW",frame2);Attach(frame2,nullptr);
 auto f2=(Frame*)frame2->data;assert(f2 && frame2->period==50 && f2->eventHook);
 auto b2=Make(L"ReBarWindow32",w2);auto u2=Make(L"UpBand",b2);
 Event(f2->eventHook,EVENT_OBJECT_CREATE,u2);Pump();assert(!u2->hidden && frame2->period==50);
 b2->bands.push_back(u2);Event(f2->eventHook,EVENT_OBJECT_CREATE,b2);Event(f2->eventHook,EVENT_OBJECT_SHOW,u2);
 assert(queue.size()==1 && !u2->hidden);Pump();assert(u2->hidden && frame2->period==1200);
 auto f1=(Frame*)frame->data;Event(f1->eventHook,EVENT_OBJECT_SHOW,u2);assert(queue.empty());
 u2->parent=nullptr;b2->children.clear();b2->bands.clear();auto replacement=Make(L"UpBand",b2);b2->bands.push_back(replacement);
 Event(f2->eventHook,EVENT_OBJECT_REORDER,b2,OBJID_CLIENT);Pump();assert(replacement->hidden);
 auto frame4=Make(L"CabinetWClass");auto parent4=Make(L"OtherExplorerParent",frame4);
 auto b4=Make(L"ReBarWindow32",parent4);auto u4=Make(L"UpBand",b4);b4->bands.push_back(u4);
 Attach(frame4,nullptr);assert(!u4->hidden && frame4->period==50);
 Make(L"TravelBand",b4);auto f4=(Frame*)frame4->data;Event(f4->eventHook,EVENT_OBJECT_REORDER,b4,OBJID_CLIENT);
 Pump();assert(u4->hidden && frame4->period==1200);
 hookFailure=true;auto frame3=Make(L"CabinetWClass");auto w3=Make(L"WorkerW",frame3);Attach(frame3,nullptr);
 assert(frame3->period==50 && !((Frame*)frame3->data)->eventHook);auto b3=Make(L"ReBarWindow32",w3);auto u3=Make(L"UpBand",b3);b3->bands.push_back(u3);
 Tick(frame3,50);assert(u3->hidden && frame3->period==1200);hookFailure=false;
 simulatedOptions=0;Tick(frame,1200);Tick(frame2,1200);Tick(frame3,1200);Tick(frame4,1200);
 assert(!up->hidden&&!replacement->hidden&&!u3->hidden&&!u4->hidden&&locks==0);
 assert(!frame->subclass&&!frame2->subclass&&!frame3->subclass&&!frame4->subclass);
 simulatedOptions=HideUp|HideSearch;auto frame5=Make(L"CabinetWClass");auto w5=Make(L"WorkerW",frame5);
 auto b5=Make(L"ReBarWindow32",w5);auto u5=Make(L"UpBand",b5);auto s5=Make(L"UniversalSearchBand",b5);b5->bands={u5,s5};Attach(frame5,nullptr);
 assert(u5->hidden && s5->hidden && (frame5->property&4) && (frame5->property&8) && !(frame5->property&16));
 simulatedOptions=HideUp;Tick(frame5,1200);assert(u5->hidden && !s5->hidden);
 simulatedOptions=0;Tick(frame5,1200);assert(!u5->hidden && !frame5->subclass && locks==0);
 simulatedOptions=HideBack|HideForward|HideHistory;auto travelFrame=Make(L"CabinetWClass");
 auto travelWorker=Make(L"WorkerW",travelFrame);auto travelRebar=Make(L"ReBarWindow32",travelWorker);
 auto travelUp=Make(L"UpBand",travelRebar);travelRebar->bands={travelUp};Attach(travelFrame,nullptr);
 assert((travelFrame->property&(BackApplied|ForwardApplied|HistoryApplied))==(BackApplied|ForwardApplied|HistoryApplied));
 simulatedTravelAvailable=false;Tick(travelFrame,1200);assert(!(travelFrame->property&(BackApplied|ForwardApplied|HistoryApplied)));
 simulatedOptions=0;Tick(travelFrame,1200);simulatedTravelAvailable=true;assert(locks==0);
 simulatedModernLayout=true;simulatedOptions=HideBack|HideForward|HideHistory|TravelReorder;
 auto travelModern=Make(L"CabinetWClass");auto travelModernWorker=Make(L"WorkerW",travelModern);
 auto travelModernRebar=Make(L"ReBarWindow32",travelModernWorker);auto travelModernUp=Make(L"UpBand",travelModernRebar);
 travelModernRebar->bands={travelModernUp};Attach(travelModern,nullptr);
 assert((travelModern->property&TravelNotApplicable)!=0 && !(travelModern->property&(BackApplied|ForwardApplied|HistoryApplied|TravelOrderApplied)));
 simulatedOptions=0;Tick(travelModern,1200);simulatedModernLayout=false;assert(locks==0);
 // Address, search, and Up are independent bands. Disabling or replacing an
 // address band must restore exactly that band, not its neighbours.
 simulatedOptions=HideAddress;auto frameAddress=Make(L"CabinetWClass");auto wa=Make(L"WorkerW",frameAddress);
 auto ba=Make(L"ReBarWindow32",wa);auto ua=Make(L"UpBand",ba);auto sa=Make(L"UniversalSearchBand",ba);
 auto aa=Make(L"Address Band Root",ba);ba->bands={ua,sa,aa};Attach(frameAddress,nullptr);
 assert(aa->hidden && !ua->hidden && !sa->hidden && (frameAddress->property&AddressApplied));
 simulatedOptions=HideSearch;Tick(frameAddress,1200);assert(!aa->hidden&&sa->hidden&&!ua->hidden);
 simulatedOptions=HideAddress;Tick(frameAddress,1200);assert(aa->hidden&&!sa->hidden);
 aa->alive=false;ba->bands.pop_back();auto replacementAddress=Make(L"Address Band Root",ba);ba->bands.push_back(replacementAddress);
 Event(((Frame*)frameAddress->data)->eventHook,EVENT_OBJECT_CREATE,replacementAddress);Pump();
 assert(replacementAddress->hidden && (frameAddress->property&AddressApplied));
 simulatedOptions=0;Tick(frameAddress,1200);assert(!replacementAddress->hidden&&locks==0);
 // Modern windows, including builds retaining a rebar, use the XAML target.
 simulatedModernEnabled=true;simulatedModernLayout=true;simulatedOptions=HideAddress;
 auto frameModernAddress=Make(L"CabinetWClass");auto wm=Make(L"WorkerW",frameModernAddress);
 auto bm=Make(L"ReBarWindow32",wm);auto um=Make(L"UpBand",bm);bm->bands={um};Attach(frameModernAddress,nullptr);
 assert((frameModernAddress->property&AddressApplied)&&simulatedModernFlags==HideAddress&&!um->hidden);
 auto unusedClassicAddress=Make(L"Address Band Root",bm);bm->bands.push_back(unusedClassicAddress);
 Event(((Frame*)frameModernAddress->data)->eventHook,EVENT_OBJECT_CREATE,unusedClassicAddress);Pump();
 assert((frameModernAddress->property&AddressApplied)&&!unusedClassicAddress->hidden);
 simulatedOptions=0;Tick(frameModernAddress,1200);simulatedModernEnabled=false;simulatedModernLayout=false;assert(locks==0);
 simulatedOptions=FileToolbarFlag;auto frame6=Make(L"CabinetWClass");auto w6=Make(L"WorkerW",frame6);auto b6=Make(L"ReBarWindow32",w6);auto u6=Make(L"UpBand",b6);b6->bands={u6};
 auto viewH1=Make(L"SHELLDLL_DefView",frame6);auto viewH2=Make(L"SHELLDLL_DefView",frame6);
 IShellView sv1{viewH1},sv2{viewH2};IShellBrowser sb1{&sv1},sb2{&sv2};
 Attach(frame6,&sb1);assert(!(frame6->property&32));Tick(frame6,99);assert(!(frame6->property&32));
 Tick(frame6,1);assert((frame6->property&32) && starts==1);
 int oldQueries=stateQueries,oldStarts=starts;simulatedState=1;
 auto selectedFrame=(Frame*)frame6->data;Event(selectedFrame->eventHook,EVENT_OBJECT_SELECTION,viewH1,OBJID_CLIENT,1);Pump();
 assert(stateQueries==oldQueries+1&&lastAvailable==1&&starts==oldStarts);
 oldQueries=stateQueries;simulatedState=2;InvalidateToolbarState(frame6);Pump();
 assert(stateQueries==oldQueries+1&&lastAvailable==2&&starts==oldStarts);
 oldQueries=stateQueries;simulatedState=3;
 auto itemsView=Make(L"DirectUIHWND",viewH1);
 Event(selectedFrame->eventHook,EVENT_OBJECT_SELECTION,itemsView,1,0);Pump();
 assert(stateQueries==oldQueries+1&&lastAvailable==3);
 oldQueries=stateQueries;simulatedState=4;
 Event(selectedFrame->eventHook,EVENT_OBJECT_STATECHANGE,itemsView,1,0);Pump();
 assert(stateQueries==oldQueries+1&&lastAvailable==4);
 oldQueries=stateQueries;
 auto ownToolbar=Make(TOOLBARCLASSNAMEW,b6);
 Event(selectedFrame->eventHook,EVENT_OBJECT_STATECHANGE,ownToolbar,OBJID_CLIENT,1);Pump();
 assert(stateQueries==oldQueries);
 Attach(frame6,&sb1);Attach(frame6,&sb2);
 auto f6=(Frame*)frame6->data;assert(f6->browsers[0].owners==2);
 RunFileAction(frame6,FileAction::Delete);assert(executed==0 && warnings==1);
 viewH2->style=0;RunFileAction(frame6,FileAction::Copy);assert(executed==1 && lastBrowser==&sb1);
 f6->RemoveBrowser(&sb1);assert(f6->browsers[0].owners==1);f6->RemoveBrowser(&sb1);assert(f6->browsers[0].value==nullptr);
 viewH2->style=WS_VISIBLE;RunFileAction(frame6,FileAction::Copy);assert(executed==2 && lastBrowser==&sb2);
 simulatedOptions=HideUp;Tick(frame6,1200);assert(stops==1 && !(frame6->property&32));
 simulatedOptions=0;Tick(frame6,1200);assert(locks==0);
 simulatedOptions=FileToolbarFlag;auto frame7=Make(L"CabinetWClass");auto w7=Make(L"WorkerW",frame7);auto b7=Make(L"ReBarWindow32",w7);auto u7=Make(L"UpBand",b7);b7->bands={u7};
 auto viewH7=Make(L"SHELLDLL_DefView",frame7);IShellView sv7{viewH7};IShellBrowser sb7{&sv7};
 Attach(frame7,nullptr);assert(!(frame7->property&32) && starts==1);
 Attach(frame7,&sb7);Pump();assert(!(frame7->property&32));Tick(frame7,100);assert((frame7->property&32) && starts==2);
 auto f7=(Frame*)frame7->data;f7->RemoveBrowser(&sb7);RequestFrameUpdate(frame7);Pump();assert(!(frame7->property&32) && stops==2);
 simulatedOptions=0;Tick(frame7,1200);assert(locks==0);
 simulatedOptions=FileToolbarFlag;induceReentrantFailure=true;
 auto frame8=Make(L"CabinetWClass");auto w8=Make(L"WorkerW",frame8);auto b8=Make(L"ReBarWindow32",w8);auto u8=Make(L"UpBand",b8);b8->bands={u8};
 auto v8=Make(L"SHELLDLL_DefView",frame8);IShellView sv8{v8};IShellBrowser sb8{&sv8};Attach(frame8,&sb8);
 assert(failedAttempts==0);Tick(frame8,100);assert(failedAttempts==1 && queue.empty());
 auto f8=(Frame*)frame8->data;
 for(int i=0;i<200;++i){Event(f8->eventHook,EVENT_OBJECT_REORDER,b8);Pump();Tick(frame8,10);}
 assert(failedAttempts<=4 && queue.empty());
 int before=failedAttempts;++simulatedToolbarSettings.revision;Tick(frame8,250);assert(failedAttempts==before+1);
 induceReentrantFailure=false;++simulatedToolbarSettings.revision;Tick(frame8,250);assert((frame8->property&32)!=0);
 simulatedOptions=0;Tick(frame8,1200);assert(locks==0);
 simulatedOptions=FileToolbarFlag;auto frame9=Make(L"CabinetWClass");auto w9=Make(L"WorkerW",frame9);auto b9=Make(L"ReBarWindow32",w9);auto u9=Make(L"UpBand",b9);b9->bands={u9};
 auto v9=Make(L"SHELLDLL_DefView",frame9);IShellView sv9{v9};IShellBrowser sb9{&sv9};Attach(frame9,&sb9);Tick(frame9,100);assert((frame9->property&32)!=0);
 failStop=true;simulatedOptions=0;Tick(frame9,1200);failStop=false;assert(abandons==1&&!frame9->subclass&&locks==0);
 // If a browser exists but its view isn't ready, preserve the original 500 ms fallback.
 simulatedOptions=FileToolbarFlag;auto frame10=Make(L"CabinetWClass");auto w10=Make(L"WorkerW",frame10);auto b10=Make(L"ReBarWindow32",w10);auto u10=Make(L"UpBand",b10);b10->bands={u10};
 IShellBrowser sb10{nullptr};Attach(frame10,&sb10);Tick(frame10,100);assert(!(frame10->property&32));
 Tick(frame10,399);assert(!(frame10->property&32));Tick(frame10,1);assert((frame10->property&32)!=0);
 simulatedOptions=0;Tick(frame10,1200);assert(locks==0);
 // Even a ready view must not cause toolbar insertion while its frame is invisible.
 simulatedOptions=FileToolbarFlag;auto frame11=Make(L"CabinetWClass");frame11->style=0;auto w11=Make(L"WorkerW",frame11);
 auto b11=Make(L"ReBarWindow32",w11);auto u11=Make(L"UpBand",b11);b11->bands={u11};auto v11=Make(L"SHELLDLL_DefView",frame11);
 IShellView sv11{v11};IShellBrowser sb11{&sv11};Attach(frame11,&sb11);Tick(frame11,500);assert(!(frame11->property&32));
 frame11->style=WS_VISIBLE;Tick(frame11,50);assert((frame11->property&32)!=0);
 simulatedOptions=0;Tick(frame11,1200);assert(locks==0);
 // Late browser attachment wakes an already-idle frame without waiting for its timer.
 simulatedOptions=FileToolbarFlag;auto frame12=Make(L"CabinetWClass");auto w12=Make(L"WorkerW",frame12);
 auto b12=Make(L"ReBarWindow32",w12);auto u12=Make(L"UpBand",b12);b12->bands={u12};auto v12=Make(L"SHELLDLL_DefView",frame12);
 IShellView sv12{v12};IShellBrowser sb12{&sv12};Attach(frame12,nullptr);Tick(frame12,3000);assert(frame12->period==1200&&!(frame12->property&32));
 Attach(frame12,&sb12);Pump();assert((frame12->property&32)!=0);
 simulatedOptions=0;Tick(frame12,1200);assert(locks==0);
 // A modern Explorer host never receives toolbar commands, and reports them
 // as not applicable; other modern features continue to run independently.
 simulatedModernEnabled=true;simulatedModernFlags=0;simulatedOptions=FileToolbarFlag;
 auto frame13=Make(L"CabinetWClass");Make(L"Microsoft.UI.Content.DesktopChildSiteBridge",frame13);auto view13=Make(L"SHELLDLL_DefView",frame13);
 IShellView sv13{view13};IShellBrowser sb13{&sv13};int beforeStarts=starts;Attach(frame13,&sb13);
 Tick(frame13,99);Tick(frame13,1);assert(!(frame13->property&32)&&(frame13->property&64)&&starts==beforeStarts&&simulatedModernFlags==0);
 simulatedOptions=FileToolbarFlag|HideSearch;Tick(frame13,1200);assert(simulatedModernFlags==HideSearch&&(frame13->property&8)&&(frame13->property&64));
 simulatedOptions=0;Tick(frame13,1200);simulatedModernEnabled=false;assert(locks==0);
 // Earlier Windows 11 modern layouts can still contain a classic rebar.
 // Selection of the modern layout suppresses insertion even in that case.
 simulatedOptions=FileToolbarFlag;simulatedModernLayout=true;
 auto frame15=Make(L"CabinetWClass");auto w15=Make(L"WorkerW",frame15);auto b15=Make(L"ReBarWindow32",w15);auto u15=Make(L"UpBand",b15);b15->bands={u15};
 auto v15=Make(L"SHELLDLL_DefView",frame15);IShellView sv15{v15};IShellBrowser sb15{&sv15};beforeStarts=starts;Attach(frame15,&sb15);Tick(frame15,100);
 assert((frame15->property&64)&&!(frame15->property&32)&&starts==beforeStarts);
 simulatedModernLayout=false;Tick(frame15,1200);assert((frame15->property&32)&&!(frame15->property&64)&&starts==beforeStarts+1);
 simulatedModernLayout=true;Tick(frame15,1200);assert((frame15->property&64)&&!(frame15->property&32));
 simulatedModernLayout=false;simulatedOptions=0;Tick(frame15,1200);assert(locks==0);
 // Detaching the browser while its view is queried must not start a toolbar
 // or enqueue a re-entrant update loop.
 simulatedOptions=FileToolbarFlag;auto frame14=Make(L"CabinetWClass");auto w14=Make(L"WorkerW",frame14);
 auto b14=Make(L"ReBarWindow32",w14);auto u14=Make(L"UpBand",b14);b14->bands={u14};auto v14=Make(L"SHELLDLL_DefView",frame14);
 IShellView sv14{v14};IShellBrowser sb14{&sv14};Attach(frame14,&sb14);
 queryFrame=frame14;queryBrowser=&sb14;onBrowserQuery=RemoveBrowserDuringQuery;Tick(frame14,100);
 assert(!(frame14->property&32)&&!reinterpret_cast<Frame*>(frame14->data)->HasBrowser()&&queue.empty());
 simulatedOptions=0;Tick(frame14,1200);assert(locks==0);
 // Caption placement is independent of the navigation bar. It reports
 // failure, resumes when supported, and restores on disable and detach.
 simulatedOptions=CaptionLeftFlag;simulatedCaptionApplied=false;
 auto frame16=Make(L"CabinetWClass");Attach(frame16,nullptr);
 assert(!(frame16->property&CaptionApplied));
 simulatedCaptionApplied=true;Tick(frame16,50);assert(frame16->property&CaptionApplied);
 int oldRestores=captionRestores;simulatedOptions=HideSearch;Tick(frame16,1200);
 assert(!(frame16->property&CaptionApplied)&&captionRestores==oldRestores+1);
 simulatedOptions=CaptionLeftFlag;Tick(frame16,1200);assert(frame16->property&CaptionApplied);
 simulatedOptions=0;Tick(frame16,1200);assert(locks==0&&captionRestores==oldRestores+2);
 // Closing a frame via WM_NCDESTROY keeps module lock held across DefSubclassProc so COM cannot unload the DLL prematurely.
 simulatedOptions=FileToolbarFlag;auto frame17=Make(L"CabinetWClass");Attach(frame17,nullptr);assert(locks==1);
 bool checkedDefSubclassLock=false;
 onDefSubclass=[](HWND,UINT m){if(m==WM_NCDESTROY)assert(locks>0);};
 auto verifyLock=[](HWND,UINT m){assert(m!=WM_NCDESTROY||locks>0);};
 onDefSubclass=verifyLock;
 SendMessageW(frame17,WM_NCDESTROY,0,0);
 checkedDefSubclassLock=true;
 onDefSubclass=nullptr;
 assert(checkedDefSubclassLock&&locks==0&&!frame17->subclass);
 // Showing a hidden frame applies CaptionLeft synchronously on WM_ACTIVATE / WM_WINDOWPOSCHANGED without waiting for timers.
 simulatedOptions=FileToolbarFlag|CaptionLeftFlag;simulatedCaptionApplied=true;
 auto frame18=Make(L"CabinetWClass");frame18->style=0;Attach(frame18,nullptr);
 assert(!(frame18->property&CaptionApplied));
 frame18->style=WS_VISIBLE;
 SendMessageW(frame18,WM_ACTIVATE,1,0);
 assert((frame18->property&CaptionApplied)!=0);
 queue.clear();
 simulatedOptions=0;Tick(frame18,1200);assert(locks==0);
 simulatedOptions=CaptionLeftFlag;
 auto frame19=Make(L"CabinetWClass");frame19->style=0;Attach(frame19,nullptr);
 assert(!(frame19->property&CaptionApplied));
 frame19->style=WS_VISIBLE;
 WINDOWPOS showPos{frame19,nullptr,0,0,800,600,SWP_SHOWWINDOW};
 SendMessageW(frame19,WM_WINDOWPOSCHANGED,0,reinterpret_cast<LPARAM>(&showPos));
 assert((frame19->property&CaptionApplied)!=0);
 simulatedOptions=0;Tick(frame19,1200);assert(locks==0);
 puts("PASS Explorer startup readiness, visibility, bounded retries, search-band validation and restoration");
}
