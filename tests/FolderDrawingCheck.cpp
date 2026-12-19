#include <cassert>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
#include "ToolbarPalette.h"
#define FALSE 0
using BOOL=int;using COLORREF=uint32_t;using HDC=void*;using HWND=void*;using HIMAGELIST=void*;using HTHEME=void*;using HICON=void*;
struct RECT{int left,top,right,bottom;};
constexpr int LVP_LISTITEM=1,LISS_HOT=2,LISS_HOTSELECTED=6,COLOR_WINDOWTEXT=8,DI_NORMAL=3,ILD_TRANSPARENT=1;
constexpr COLORREF CLR_INVALID=0xffffffffu;
#define SUCCEEDED(x) ((x)>=0)
int opens=0,closes=0,themesDrawn=0,imagesDrawn=0,iconCreates=0,iconsDestroyed=0,iconsDrawn=0,lastState=0;
bool sizeWorks=true,partWorks=true,themeWorks=true,imageWorks=true,iconWorks=true;
int openOnly=-1;COLORREF sampled=0xffffff,lastInk=0;std::vector<std::wstring> names;
BOOL ImageList_GetIconSize(HIMAGELIST,int*w,int*h){if(!sizeWorks)return 0;*w=16;*h=16;return 1;}
HTHEME OpenThemeData(HWND,const wchar_t*n){names.emplace_back(n);int current=opens++;return openOnly<0||current==openOnly?reinterpret_cast<HTHEME>(1):nullptr;}
BOOL IsThemePartDefined(HTHEME,int,int){return partWorks;}
int DrawThemeBackground(HTHEME,HDC,int,int state,const RECT*,const RECT*){++themesDrawn;lastState=state;return themeWorks?0:-1;}
int CloseThemeData(HTHEME){++closes;return 0;}
COLORREF GetPixel(HDC,int,int){return sampled;}
COLORREF GetSysColor(int){return 0;}
HICON DefaultIcon(unsigned,int,COLORREF ink){++iconCreates;lastInk=ink;return iconWorks?reinterpret_cast<HICON>(2):nullptr;}
BOOL DrawIconEx(HDC,int,int,HICON,int,int,int,void*,int){++iconsDrawn;return iconWorks;}
BOOL DestroyIcon(HICON){++iconsDestroyed;return 1;}
BOOL ImageList_Draw(HIMAGELIST,int,HDC,int,int,int){++imagesDrawn;return imageWorks;}
namespace TharaNav {
#include "FolderDrawingImpl.inc"
}
int main(){using namespace TharaNav;auto handle=reinterpret_cast<void*>(1);RECT rc{0,0,32,32};
 // Fallback to the next available theme and use a legible built-in icon.
 openOnly=1;assert(DrawFolderCommand(handle,handle,0,0,true,false,0xffffff,handle,rc,false));
 assert(opens==2&&closes==1&&themesDrawn==1&&lastState==LISS_HOT&&iconsDrawn==1&&iconsDestroyed==1&&lastInk!=0xffffff);
 assert(names[0]==L"ItemsView::ListView"&&names[1]==L"Explorer::ListView");
 // A custom icon must never be recolored.
 int oldIcons=iconCreates;openOnly=-1;assert(DrawFolderCommand(handle,handle,0,0,false,false,0,handle,rc,true));
 assert(lastState==LISS_HOTSELECTED&&imagesDrawn==1&&iconCreates==oldIcons);
 // An explicitly chosen built-in color must also stay unchanged on hover.
 assert(DrawFolderCommand(handle,handle,0,0,true,true,0xffffff,handle,rc,false));
 assert(iconCreates==oldIcons && imagesDrawn==2);
 // If the visual style cannot paint, allow the normal toolbar to paint.
 themeWorks=false;int oldImages=imagesDrawn;assert(!DrawFolderCommand(handle,handle,0,0,false,false,0,handle,rc,false));assert(imagesDrawn==oldImages);
 themeWorks=true;partWorks=false;assert(!DrawFolderCommand(handle,handle,0,0,false,false,0,handle,rc,false));partWorks=true;
 imageWorks=false;assert(!DrawFolderCommand(handle,handle,0,0,false,false,0,handle,rc,false));
 sizeWorks=false;int oldOpens=opens;assert(!DrawFolderCommand(handle,handle,0,0,true,false,0,handle,rc,false));assert(opens==oldOpens);
 puts("PASS alternate folder drawing, theme fallback, icon contrast, custom icons, and failed drawing");
}
