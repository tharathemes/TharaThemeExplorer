#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <new>
#include <map>
#include <string>
#include <vector>
#define STDMETHODCALLTYPE
using LONG=int;using ULONG=unsigned;using DWORD=unsigned;using ULONGLONG=uint64_t;using HRESULT=int;using UINT32=unsigned;using INT64=long long;using boolean=bool;using HWND=int;using REFIID=int;
constexpr HRESULT S_OK=0,E_POINTER=-1,E_NOINTERFACE=-2,E_FAIL=-3;constexpr int IID_IUnknown=1,iid_RoutedEvent=2,iid_ICommandBar=3,iid_IXamlReaderStatics=4,iid_CommandVector=5,iid_ICommandBarElement=6,iid_IButtonBase=7,iid_IGrid=8,iid_IPanel=9,iid_IGridStatics=10,iid_ColumnVector=11,iid_ElementVector=12,iid_IColumnDefinition=13,iid_IUIElement=14,iid_IAppBarButton=15,iid_IFrameworkElement=16,iid_IControl=17;
constexpr DWORD INVALID_FILE_ATTRIBUTES=0xffffffff,FILE_ATTRIBUTE_DIRECTORY=16;
#define FAILED(x) ((x)<0)
#define SUCCEEDED(x) ((x)>=0)
ULONGLONG simulatedTime=1000;ULONGLONG GetTickCount64(){return simulatedTime;}
LONG InterlockedIncrement(LONG*p){return ++*p;}LONG InterlockedDecrement(LONG*p){return --*p;}DWORD GetFileAttributesW(const wchar_t*){return 0;}
struct IUnknown{virtual HRESULT QueryInterface(REFIID,void**)=0;virtual ULONG AddRef()=0;virtual ULONG Release()=0;protected:virtual ~IUnknown()=default;};
struct IInspectable:virtual IUnknown{};struct RoutedEvent:virtual IUnknown{virtual HRESULT Invoke(IInspectable*,IInspectable*)=0;};
struct IDependencyObject:virtual IInspectable{};struct IUIElement:virtual IInspectable{int column=0;};struct IColumnDefinition:virtual IInspectable{};
struct IAppBarButton:virtual IInspectable{};struct IFrameworkElement:virtual IInspectable{std::wstring name;};
struct IControl:virtual IInspectable{virtual HRESULT get_Foreground(IInspectable**)=0;virtual HRESULT put_Foreground(IInspectable*)=0;virtual HRESULT get_Background(IInspectable**)=0;virtual HRESULT put_Background(IInspectable*)=0;};
struct ICommandBarElement:virtual IInspectable{};struct IButtonBase:virtual IInspectable{virtual HRESULT add_Click(IUnknown*,INT64*)=0;virtual HRESULT remove_Click(INT64)=0;};
struct ICommandBar:virtual IInspectable{virtual HRESULT get_PrimaryCommands(IInspectable**)=0;};
struct CommandVector:virtual IInspectable{virtual HRESULT GetAt(UINT32,IInspectable**)=0;virtual HRESULT get_Size(UINT32*)=0;virtual HRESULT IndexOf(IInspectable*,UINT32*,boolean*)=0;virtual HRESULT RemoveAt(UINT32)=0;virtual HRESULT Append(IInspectable*)=0;};
using ObjectVector=CommandVector;
struct IGrid:virtual IInspectable{virtual HRESULT get_ColumnDefinitions(IInspectable**)=0;};
struct IPanel:virtual IInspectable{virtual HRESULT get_Children(IInspectable**)=0;};
struct IGridStatics:virtual IInspectable{virtual HRESULT SetColumn(IInspectable*,int)=0;};
struct IXamlReaderStatics:virtual IInspectable{virtual HRESULT Load(const wchar_t*,IInspectable**)=0;};
template<class T>struct ComPtr{T*p=nullptr;ComPtr()=default;ComPtr(T*v):p(v){if(p)p->AddRef();}ComPtr(const ComPtr&v):ComPtr(v.p){}~ComPtr(){Reset();}
 ComPtr&operator=(const ComPtr&v){if(this!=&v){T*n=v.p;if(n)n->AddRef();Reset();p=n;}return *this;}T*Get()const{return p;}T**GetAddressOf(){return &p;}T*operator->()const{return p;}explicit operator bool()const{return p;}
 void Reset(){if(p){T*old=p;p=nullptr;old->Release();}}void Attach(T*v){Reset();p=v;}};
struct Base:virtual IInspectable{LONG refs=1;HRESULT QueryInterface(REFIID,void**)override{return E_NOINTERFACE;}ULONG AddRef()override{return InterlockedIncrement(&refs);}ULONG Release()override{auto n=InterlockedDecrement(&refs);if(!n)delete this;return n;}virtual ~Base()=default;};
int handlers=0,removed=0,readCount=0,appendCalls=0,failAtAppend=-1,mutateThenFailAtAppend=-1;bool failSet=false;
struct Button:Base,ICommandBarElement,IButtonBase,IAppBarButton,IFrameworkElement,IControl{RoutedEvent*event=nullptr;IInspectable*fg=nullptr,*bg=nullptr;std::wstring markup;explicit Button(const wchar_t*s):markup(s){}
 HRESULT add_Click(IUnknown*raw,INT64*t)override{event=dynamic_cast<RoutedEvent*>(raw);if(!event)return E_NOINTERFACE;event->AddRef();handlers++;*t=1;return S_OK;}
 HRESULT remove_Click(INT64)override{if(event){auto e=event;event=nullptr;e->Release();handlers--;removed++;}return S_OK;}
 HRESULT get_Foreground(IInspectable**out)override{*out=fg;if(fg)fg->AddRef();return S_OK;}
 HRESULT put_Foreground(IInspectable*value)override{if(value)value->AddRef();if(fg)fg->Release();fg=value;return S_OK;}
 HRESULT get_Background(IInspectable**out)override{*out=bg;if(bg)bg->AddRef();return S_OK;}
 HRESULT put_Background(IInspectable*value)override{if(value)value->AddRef();if(bg)bg->Release();bg=value;return S_OK;}
 ~Button(){if(fg)fg->Release();if(bg)bg->Release();if(event){event->Release();handlers--;}}};
struct Vector:Base,CommandVector{std::vector<IInspectable*>items;bool failIndex=false,falseIndex=false,wrongIndex=false,failRead=false,failRemove=false;
 HRESULT GetAt(UINT32 i,IInspectable**out)override{if(failRead||i>=items.size())return E_FAIL;*out=items[i];(*out)->AddRef();return S_OK;}
 HRESULT get_Size(UINT32*out)override{if(failRead)return E_FAIL;*out=items.size();return S_OK;}
 HRESULT IndexOf(IInspectable*p,UINT32*i,boolean*f)override{if(failIndex)return E_FAIL;*f=false;if(falseIndex)return S_OK;if(wrongIndex&&!items.empty()){*i=0;*f=true;return S_OK;}for(UINT32 n=0;n<items.size();++n)if(items[n]==p){*i=n;*f=true;break;}return S_OK;}
 HRESULT RemoveAt(UINT32 i)override{if(failRemove||i>=items.size())return E_FAIL;auto p=items[i];items.erase(items.begin()+i);p->Release();return S_OK;}
 HRESULT Append(IInspectable*p)override{int call=appendCalls++;if(call==failAtAppend)return E_FAIL;p->AddRef();items.push_back(p);return call==mutateThenFailAtAppend?E_FAIL:S_OK;}
 ~Vector(){for(auto p:items)p->Release();}};
struct Column:Base,IColumnDefinition{};
struct Bar:Base,IDependencyObject,IUIElement,ICommandBar{Vector*v=new Vector;HRESULT get_PrimaryCommands(IInspectable**out)override{v->AddRef();*out=v;return S_OK;}~Bar(){v->Release();}};
struct Grid:Base,IDependencyObject,IGrid,IPanel{Vector*cols=new Vector,*kids=new Vector;
 Grid(){auto c=new Column;cols->Append(c);c->Release();}
 HRESULT get_ColumnDefinitions(IInspectable**out)override{cols->AddRef();*out=cols;return S_OK;}
 HRESULT get_Children(IInspectable**out)override{kids->AddRef();*out=kids;return S_OK;}
 ~Grid(){cols->Release();kids->Release();}};
struct GridStatics:Base,IGridStatics{HRESULT SetColumn(IInspectable*p,int n)override{if(failSet)return E_FAIL;auto ui=dynamic_cast<IUIElement*>(p);if(!ui)return E_FAIL;ui->column=n;return S_OK;}};
std::wstring lastBarMarkup;bool rejectAltMarkup=false;int rejectedAltMarkup=0;
struct Reader:Base,IXamlReaderStatics{HRESULT Load(const wchar_t*s,IInspectable**out)override{readCount++;std::wstring v(s);if(rejectAltMarkup && v.find(L"ListViewItemBackgroundPointerOver")!=std::wstring::npos){++rejectedAltMarkup;return E_FAIL;}if(v.find(L"<ColumnDefinition ")==0)*out=new Column;else if(v.find(L"<CommandBar ")==0){lastBarMarkup=v;*out=new Bar;}else *out=new Button(s);return S_OK;}};
template<class T>ComPtr<T> As(IUnknown*p,int){T*obj=dynamic_cast<T*>(p);return ComPtr<T>(obj);}
template<class T>ComPtr<T> Factory(const wchar_t*,int){return {};}
template<>ComPtr<IXamlReaderStatics> Factory(const wchar_t*,int){ComPtr<IXamlReaderStatics>p;p.Attach(new Reader);return p;}
template<>ComPtr<IGridStatics> Factory(const wchar_t*,int){ComPtr<IGridStatics>p;p.Attach(new GridStatics);return p;}
struct StringRef{const wchar_t*value;StringRef(const wchar_t*p):value(p){}};
namespace TharaNav {
LONG locks=0;constexpr unsigned ToolbarCount=9;constexpr DWORD ToolbarMask=511;
bool Named(IFrameworkElement*element,const wchar_t*name){return element&&element->name==name;}
std::map<HWND,void*> owners;
bool ClaimToolbarOwner(HWND frame,void*owner){auto existing=owners.find(frame);if(existing!=owners.end())return existing->second==owner;owners[frame]=owner;return true;}
void ReleaseToolbarOwner(HWND frame,void*owner){auto existing=owners.find(frame);if(existing!=owners.end()&&existing->second==owner)owners.erase(existing);}
void AbandonToolbarOwner(HWND frame,void*owner){auto existing=owners.find(frame);if(existing!=owners.end()&&existing->second==owner)existing->second=reinterpret_cast<void*>(1);}
enum class FileAction{Copy,Paste,Cut,Delete,Rename,Refresh,NewFolder,Selection,ViewMode};
struct ToolbarSettings{DWORD enabled=0,right=0,revision=0;bool altBackground=false;DWORD left=0;bool operator!=(const ToolbarSettings&o)const{return enabled!=o.enabled||right!=o.right||revision!=o.revision||altBackground!=o.altBackground||left!=o.left;}};
#include "RetryGateImpl.inc"
std::wstring ReadToolbarIcon(unsigned i,bool uri){return i==0?(uri?L"file:///C:/icon & user's.ico":L"C:\\icon.ico"):L"";}
std::vector<FileAction>invoked;struct ModernToolbar;ModernToolbar*stopOnClick=nullptr;void RunFileAction(HWND,FileAction);
#include "ModernToolbarImpl.inc"
void RunFileAction(HWND,FileAction a){invoked.push_back(a);if(stopOnClick)stopOnClick->Stop();}
}
int main(int argc, char**argv){using namespace TharaNav;
 auto normalMarkup=ModernToolbar::Markup(0,false), altMarkup=ModernToolbar::Markup(0,true);
 assert(normalMarkup.find(L"ListViewItemBackgroundPointerOver")==std::wstring::npos);
 assert(altMarkup.find(L"ListViewItemBackgroundPointerOver")!=std::wstring::npos);
 assert(altMarkup.find(L"ListViewItemBackgroundPressed")!=std::wstring::npos);
 assert(altMarkup.find(L"TemplateBinding Icon")!=std::wstring::npos);
 assert(altMarkup.find(L"ImageIcon")!=std::wstring::npos);
 if(argc==2){
  auto f=std::fopen(argv[1],"wb");assert(f);
  for(wchar_t ch:altMarkup){if(ch>127)std::fprintf(f,"&#x%X;",(unsigned)ch);else std::fputc((unsigned char)ch,f);}
  std::fclose(f);
 }
auto left=new Bar;auto grid=new Grid;ModernToolbar toolbar;
 // Alternate markup is used on both sides and a rejected template falls back
 // to a regular button without duplicate commands or leaked event handlers.
 ToolbarSettings alt{3,2,0,true};assert(toolbar.Start(42,left,grid,alt));
 assert(left->v->items.size()==1&&grid->kids->items.size()==1&&handlers==2);
 auto altLeft=dynamic_cast<Button*>(left->v->items[0]);
 auto altBar=dynamic_cast<Bar*>(grid->kids->items[0]);
 auto altRight=dynamic_cast<Button*>(altBar->v->items[0]);
 assert(altLeft&&altRight&&altLeft->markup.find(L"ListViewItemBackgroundPointerOver")!=std::wstring::npos);
 assert(altRight->markup.find(L"ListViewItemBackgroundPointerOver")!=std::wstring::npos);
 assert(toolbar.Stop()&&left->v->items.empty()&&grid->kids->items.empty()&&handlers==0);
 rejectAltMarkup=true;simulatedTime+=300;assert(toolbar.Start(42,left,grid,alt));
 assert(rejectedAltMarkup==2&&left->v->items.size()==1&&grid->kids->items.size()==1&&handlers==2);
 auto fallback=dynamic_cast<Button*>(left->v->items[0]);assert(fallback&&fallback->markup.find(L"ListViewItemBackgroundPointerOver")==std::wstring::npos);
 assert(toolbar.Stop()&&left->v->items.empty()&&grid->kids->items.empty()&&handlers==0);
 rejectAltMarkup=false;simulatedTime+=300;
 ToolbarSettings cfg{127,(1u<<1)|(1u<<5),1};assert(toolbar.Start(42,left,grid,cfg));
 assert(toolbar.Present(cfg)&&left->v->items.size()==5&&grid->kids->items.size()==1&&grid->cols->items.size()==2&&handlers==7&&locks==7);
 auto right=dynamic_cast<Bar*>(grid->kids->items[0]);assert(right&&right->column==1&&right->v->items.size()==2);
 auto copy=dynamic_cast<Button*>(left->v->items[0]);assert(copy&&copy->markup.find(L"&amp;")!=std::wstring::npos&&copy->markup.find(L"&apos;")!=std::wstring::npos);
 assert(copy->markup.find(L"<ImageIcon Width='16' Height='16'>")!=std::wstring::npos);
 assert(copy->markup.find(L" Label='")==std::wstring::npos&&copy->markup.find(L"AutomationProperties.Name='Copy'")!=std::wstring::npos);
 auto cut=dynamic_cast<Button*>(left->v->items[1]);assert(cut&&cut->markup.find(L"<FontIcon Glyph='")!=std::wstring::npos&&cut->markup.find(L"Segoe MDL2")==std::wstring::npos);
 assert(cut->markup.find(L"FontSize='16' Width='16' Height='16'")!=std::wstring::npos);
 assert(lastBarMarkup.find(L"Margin='0,0,8,0'")!=std::wstring::npos&&lastBarMarkup.find(L"Background='Transparent'")!=std::wstring::npos);
 for(auto p:left->v->items){auto b=dynamic_cast<Button*>(p);assert(b&&b->event);b->event->Invoke(nullptr,nullptr);}
 for(auto p:right->v->items){auto b=dynamic_cast<Button*>(p);assert(b&&b->event);b->event->Invoke(nullptr,nullptr);}
 assert(invoked.size()==7&&invoked[5]==FileAction::Paste&&invoked[6]==FileAction::Refresh);
 left->v->failIndex=true;
 for(int i=0;i<5;i++){simulatedTime+=300;toolbar.Start(42,left,grid,cfg);assert(left->v->items.size()==5);}
 left->v->failIndex=false;
 left->v->falseIndex=true;for(int i=0;i<5;i++){simulatedTime+=300;assert(toolbar.Start(42,left,grid,cfg));assert(left->v->items.size()==5);}left->v->falseIndex=false;
 left->v->wrongIndex=true;grid->kids->failIndex=true;grid->cols->falseIndex=true;
 for(int i=0;i<1000;i++){simulatedTime+=300;assert(toolbar.Start(42,left,grid,cfg));assert(left->v->items.size()==5&&grid->kids->items.size()==1&&handlers==7);}
 left->v->wrongIndex=false;grid->kids->failIndex=false;grid->cols->falseIndex=false;
 {ModernToolbar other;simulatedTime+=300;assert(!other.Start(42,left,grid,cfg));assert(left->v->items.size()==5&&grid->kids->items.size()==1);}
 left->v->failIndex=true;left->v->failRead=true;simulatedTime+=300;
 assert(!toolbar.Start(42,left,grid,cfg));assert(left->v->items.size()==5&&owners.size()==1);
 left->v->failIndex=false;left->v->failRead=false;simulatedTime+=500;assert(toolbar.Start(42,left,grid,cfg));assert(left->v->items.size()==5&&grid->kids->items.size()==1);
 ToolbarSettings changed=cfg;++changed.revision;left->v->failRemove=true;simulatedTime+=300;
 assert(!toolbar.Start(42,left,grid,changed));assert(left->v->items.size()==5&&owners.size()==1);
 left->v->failRemove=false;simulatedTime+=500;assert(toolbar.Start(42,left,grid,changed));assert(left->v->items.size()==5&&grid->kids->items.size()==1);cfg=changed;
 toolbar.Stop();assert(!toolbar.Present(cfg)&&left->v->items.empty()&&grid->kids->items.empty()&&grid->cols->items.size()==1&&handlers==0&&locks==0);
 for(int step=0;step<9;step++){
  simulatedTime+=60000;mutateThenFailAtAppend=appendCalls+step;
  assert(!toolbar.Start(42,left,grid,cfg));mutateThenFailAtAppend=-1;
  assert(left->v->items.empty()&&grid->kids->items.empty()&&grid->cols->items.size()==1&&handlers==0&&owners.empty());
 }
 simulatedTime+=250;failSet=true;assert(!toolbar.Start(42,left,grid,cfg));failSet=false;assert(grid->cols->items.size()==1&&grid->kids->items.empty()&&handlers==0);
 int loaded=readCount;for(int i=0;i<100;++i)assert(!toolbar.Start(42,left,grid,cfg));assert(readCount==loaded&&handlers==0);
 simulatedTime+=500;failAtAppend=appendCalls+4;assert(!toolbar.Start(42,left,grid,cfg));failAtAppend=-1;assert(left->v->items.empty()&&grid->cols->items.size()==1&&grid->kids->items.empty()&&handlers==0&&locks==0);
 simulatedTime+=1000;ToolbarSettings rightOnly{1u<<5,1u<<5,2};assert(toolbar.Start(42,nullptr,grid,rightOnly));assert(toolbar.Present(rightOnly)&&left->v->items.empty()&&grid->kids->items.size()==1);
 ToolbarSettings rightChanged=rightOnly;++rightChanged.revision;grid->kids->failRemove=true;simulatedTime+=300;
 for(int i=0;i<5;i++){toolbar.Start(42,nullptr,grid,rightChanged);simulatedTime+=1000;assert(grid->kids->items.size()==1&&owners.size()==1);}
 grid->kids->failRemove=false;simulatedTime+=16000;assert(toolbar.Start(42,nullptr,grid,rightChanged));assert(grid->kids->items.size()==1);rightOnly=rightChanged;
 right=dynamic_cast<Bar*>(grid->kids->items[0]);auto button=dynamic_cast<Button*>(right->v->items[0]);auto event=button->event;stopOnClick=&toolbar;event->Invoke(nullptr,nullptr);stopOnClick=nullptr;
 assert(grid->kids->items.empty()&&grid->cols->items.size()==1&&handlers==0&&locks==0&&invoked.size()==8);
 simulatedTime+=250;assert(toolbar.Start(42,left,grid,cfg));auto extra=new Column;grid->cols->Append(extra);extra->Release();assert(!toolbar.Stop());assert(grid->cols->items.size()==3&&grid->kids->items.empty()&&handlers==0);
 assert(grid->cols->RemoveAt(2)==S_OK);assert(toolbar.Stop());assert(grid->cols->items.size()==1&&owners.empty());
 {
  auto nav=new Bar;auto source=new Button(L"back");source->name=L"backButton";auto light=new Base;auto dark=new Base;auto fill=new Base;
  source->put_Foreground(light);source->put_Background(fill);
  nav->v->Append(source);source->Release();auto styledGrid=new Grid;ModernToolbar styled;ToolbarSettings one{1,0,91};simulatedTime+=1000;
  assert(styled.Start(73,nav,styledGrid,one));auto applied=dynamic_cast<Button*>(nav->v->items[1]);assert(applied&&applied->fg==light&&applied->bg==fill);
  source->put_Foreground(dark);simulatedTime+=300;assert(styled.Start(73,nav,styledGrid,one)&&applied->fg==dark&&applied->bg==fill&&nav->v->items.size()==2);
  assert(styled.Stop()&&nav->v->items.size()==1);
  ToolbarSettings rightOne{1,1,92};simulatedTime+=300;assert(styled.Start(73,nav,styledGrid,rightOne));
  auto endBar=dynamic_cast<Bar*>(styledGrid->kids->items[0]);auto endButton=dynamic_cast<Button*>(endBar->v->items[0]);
  assert(endButton&&endButton->fg==dark&&endButton->bg==fill&&lastBarMarkup.find(L"Margin='0,0,8,0'")!=std::wstring::npos);
  assert(styled.Stop()&&styledGrid->kids->items.empty());nav->Release();styledGrid->Release();light->Release();dark->Release();fill->Release();
 }
 left->Release();grid->Release();puts("PASS modern command placement, identity fallback, no duplicates, ownership, bounded retries, rollback and reentrant removal");
}
