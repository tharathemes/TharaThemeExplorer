#include <cassert>
#include <cstdio>
#include <vector>
#include <algorithm>
using HRESULT=int; using UINT=unsigned; using ULONG=unsigned long; using DWORD=unsigned;
using SFGAOF=unsigned;using HWND=void*;
constexpr HRESULT S_OK=0,S_FALSE=1,E_FAIL=-1,E_INVALIDARG=-2,E_NOINTERFACE=-3;
#define FAILED(x) ((x)<0)
#define SUCCEEDED(x) ((x)>=0)
#define FALSE 0
constexpr int IID_IPersistFolder2=1,IID_IEnumIDList=2,IID_IShellFolder=3,IID_IFolderView2=4,SVGIO_ALLVIEW=2,SVGIO_SELECTION=1,SVSI_DESELECT=0,SVSI_SELECT=1,SIATTRIBFLAGS_AND=1;
constexpr SFGAOF SFGAO_CANCOPY=1,SFGAO_CANMOVE=2,SFGAO_CANDELETE=4,SFGAO_CANRENAME=8;
constexpr UINT CF_HDROP=15;constexpr const wchar_t* CFSTR_SHELLIDLIST=L"idlist";constexpr const wchar_t* CFSTR_FILEDESCRIPTORA=L"filea";constexpr const wchar_t* CFSTR_FILEDESCRIPTORW=L"filew";
bool clipboardFiles=false;UINT RegisterClipboardFormatW(const wchar_t*){static UINT next=20;return next++;}bool IsClipboardFormatAvailable(UINT){return clipboardFiles;}
struct Item { int id; };
using PITEMID_CHILD=Item*; using PCUITEMID_CHILD=const Item*; using PIDLIST_ABSOLUTE=Item*;
void CoTaskMemFree(void *p){delete static_cast<Item*>(p);}
bool ILIsEqual(const Item*a,const Item*b){return a&&b&&a->id==b->id;}
struct SelectionCycle { Item*folder{}; bool invertNext{}; ~SelectionCycle(){CoTaskMemFree(folder);} };
template<class T> class ComPtr { T*value{};public: T** GetAddressOf(){return &value;} T* Get()const{return value;} T* operator->()const{return value;} explicit operator bool()const{return value!=nullptr;} ComPtr&operator=(T*p){value=p;return *this;} };
enum FOLDERVIEWMODE {FVM_ICON=1,FVM_SMALLICON,FVM_LIST,FVM_DETAILS,FVM_TILE,FVM_CONTENT};
struct IPersistFolder2 {int id=1;HRESULT GetCurFolder(Item**p){*p=new Item{id};return S_OK;}};
struct IEnumIDList {int index=0,total=0;bool fail=false;HRESULT Next(int,Item**p,ULONG*f){if(fail)return E_FAIL;if(index==total)return S_FALSE;*p=new Item{index++};*f=1;return S_OK;}};
struct IShellFolder{bool filesystem=true;};bool FileSystemFolder(IShellFolder*f){return f&&f->filesystem;}
struct IShellItemArray{DWORD count{};SFGAOF allowed=15;HRESULT GetCount(DWORD*c){*c=count;return S_OK;}HRESULT GetAttributes(int,SFGAOF flags,SFGAOF*a){*a=flags&allowed;return S_OK;}};
struct IFolderView2 {
 IPersistFolder2 persist; IEnumIDList enumerator; IShellFolder shell;IShellItemArray items;std::vector<bool> selected; bool failState=false,failApply=false,failView=false;std::vector<FOLDERVIEWMODE> rejected; FOLDERVIEWMODE mode=FVM_DETAILS;int size=16;
 HRESULT GetFolder(int iid,void**p){*p=iid==IID_IShellFolder?static_cast<void*>(&shell):static_cast<void*>(&persist);return S_OK;}
 HRESULT Items(int,int,void**p){enumerator.index=0;enumerator.total=static_cast<int>(selected.size());*p=&enumerator;return S_OK;}
 HRESULT ItemCount(int which,int*c){*c=which==SVGIO_ALLVIEW?static_cast<int>(selected.size()):static_cast<int>(std::count(selected.begin(),selected.end(),true));return S_OK;}
 HRESULT GetSelection(int,IShellItemArray**p){items.count=static_cast<DWORD>(std::count(selected.begin(),selected.end(),true));*p=&items;return S_OK;}
 HRESULT GetSelectionState(const Item*p,DWORD*s){if(failState)return E_FAIL;*s=selected.at(p->id)?SVSI_SELECT:0;return S_OK;}
 HRESULT SelectAndPositionItems(UINT count,const Item**items,void*,DWORD flags){if(failApply)return E_FAIL;for(UINT i=0;i<count;++i)selected.at(items[i]->id)=flags==SVSI_SELECT;return S_OK;}
 HRESULT GetViewModeAndIconSize(FOLDERVIEWMODE*m,int*s){if(failView)return E_FAIL;*m=mode;*s=size;return S_OK;}
 HRESULT SetViewModeAndIconSize(FOLDERVIEWMODE m,int s){if(std::find(rejected.begin(),rejected.end(),m)!=rejected.end())return E_FAIL;mode=m;size=s;return S_OK;}
};
struct IShellView{IFolderView2*folder;HRESULT QueryInterface(int,void**p){*p=folder;return folder?S_OK:E_FAIL;}};
struct IShellBrowser{IShellView*view;};
HRESULT ActiveView(IShellBrowser*b,HWND,ComPtr<IShellView>&v,bool){if(!b||!b->view)return E_FAIL;v=b->view;return S_OK;}
enum class FileAction{Copy,Paste,Cut,Delete,Rename,Refresh,NewFolder,Selection,ViewMode};
namespace TharaNav {
#include "FileActionsCycleImpl.inc"
#include "FileActionsStateImpl.inc"
}
int main(){using namespace TharaNav;IFolderView2 view;SelectionCycle cycle;view.selected={false,true,false};
 assert(CycleSelection(&view,&cycle)==S_OK&&cycle.invertNext);assert(view.selected==std::vector<bool>({true,true,true}));
 assert(CycleSelection(&view,&cycle)==S_OK&&!cycle.invertNext);assert(view.selected==std::vector<bool>({false,false,false}));
 assert(CycleSelection(&view,&cycle)==S_OK&&cycle.invertNext);view.selected={true,false,true};
 assert(CycleSelection(&view,&cycle)==S_OK&&!cycle.invertNext);assert(view.selected==std::vector<bool>({false,true,false}));
 view.persist.id=2;assert(CycleSelection(&view,&cycle)==S_OK&&cycle.invertNext);assert(view.selected==std::vector<bool>({true,true,true}));
 view.failState=true;assert(CycleSelection(&view,&cycle)==E_FAIL&&cycle.invertNext);view.failState=false;
 view.enumerator.fail=true;assert(CycleSelection(&view,&cycle)==E_FAIL&&cycle.invertNext);view.enumerator.fail=false;
 assert(CycleViewMode(&view)==S_OK&&view.mode==FVM_LIST);assert(CycleViewMode(&view)==S_OK&&view.mode==FVM_SMALLICON);
 assert(CycleViewMode(&view)==S_OK&&view.mode==FVM_ICON&&view.size==48);assert(CycleViewMode(&view)==S_OK&&view.size==96);
 assert(CycleViewMode(&view)==S_OK&&view.size==256);assert(CycleViewMode(&view)==S_OK&&view.mode==FVM_TILE);
 view.rejected={FVM_CONTENT};assert(CycleViewMode(&view)==S_OK&&view.mode==FVM_DETAILS);
 view.failView=true;assert(CycleViewMode(&view)==E_FAIL);
 view.failView=false;view.selected={false,false};IShellView shellView{&view};IShellBrowser browser{&shellView};
 const DWORD refresh=1u<<5,newFolder=1u<<6,selection=1u<<7,viewButton=1u<<8,paste=1u<<1;
 DWORD state=QueryFileActionState(&browser,nullptr,511);assert(state==(refresh|newFolder|selection|viewButton));
 clipboardFiles=true;view.selected={true,false};state=QueryFileActionState(&browser,nullptr,511);
 assert(state==511); // One item supports all four selection commands.
 view.items.allowed=SFGAO_CANCOPY|SFGAO_CANDELETE;state=QueryFileActionState(&browser,nullptr,511);
 assert((state&1)&&!(state&(1u<<2))&&(state&(1u<<3))&&!(state&(1u<<4))&&(state&paste));
 view.items.allowed=15;view.selected={true,true};state=QueryFileActionState(&browser,nullptr,511);assert(!(state&(1u<<4)));
 view.shell.filesystem=false;state=QueryFileActionState(&browser,nullptr,511);assert(!(state&(newFolder|paste)));
 assert(QueryFileActionState(&browser,nullptr,refresh)==refresh);assert(QueryFileActionState(nullptr,nullptr,511)==0);
 puts("PASS selection cycle, folder reset, partial inversion, errors, and view-mode cycling");
}
