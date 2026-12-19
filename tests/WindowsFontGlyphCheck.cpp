#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <string>
#include <vector>
#define FALSE 0
#define TRUE 1
#define HGDI_ERROR reinterpret_cast<void *>(static_cast<intptr_t>(-1))
using BYTE=uint8_t;using WORD=uint16_t;using DWORD=uint32_t;using UINT=unsigned;using HGDIOBJ=void*;
constexpr DWORD GDI_ERROR=0xffffffffu,GGI_MARK_NONEXISTING_GLYPHS=1,GGO_GRAY8_BITMAP=6,GGO_GLYPH_INDEX=0x80;
constexpr int FW_MEDIUM=500,DEFAULT_CHARSET=1,OUT_TT_ONLY_PRECIS=7,CLIP_DEFAULT_PRECIS=0,ANTIALIASED_QUALITY=4,DEFAULT_PITCH=0,FF_DONTCARE=0,LF_FACESIZE=32,CSTR_EQUAL=2;
struct FIXED {short fract{},value{};};struct MAT2{FIXED eM11{},eM12{},eM21{},eM22{};};
struct GLYPHMETRICS {UINT gmBlackBoxX{},gmBlackBoxY{};};
struct Font{std::wstring name;int px;};struct DC{Font*selected;};using HFONT=Font*;using HDC=DC*;
using COLORREF=uint32_t;
struct BITMAPINFOHEADER{DWORD biSize{};int biWidth{},biHeight{};WORD biPlanes{},biBitCount{};DWORD biCompression{};};
struct BITMAPINFO{BITMAPINFOHEADER bmiHeader{};};
struct Bitmap{std::vector<DWORD> pixels;};using HBITMAP=Bitmap*;
struct ICONINFO{int fIcon{};HBITMAP hbmColor{},hbmMask{};};
struct Icon{std::vector<DWORD> pixels;};using HICON=Icon*;
constexpr int BI_RGB=0,DIB_RGB_COLORS=0;
#define GetRValue(c) ((c)&0xffu)
#define GetGValue(c) (((c)>>8)&0xffu)
#define GetBValue(c) (((c)>>16)&0xffu)
int liveBitmap=0,fallbackCalls=0;bool failDib=false,failMask=false,failIcon=false;
Font stock{L"Stock",12};int liveDC=0,liveFont=0,outlineCalls=0,createFontCalls=0;std::vector<std::wstring> requested;std::vector<int> heights;
bool fluent=true,mdl2=true,missingFluentGlyph=false,failDC=false,failFont=false,failSelect=false,failGlyph=false,failOutline=false,badBuffer=false,emptyPixels=false,oversized=false;
wchar_t lastCharacter=0;
HDC CreateCompatibleDC(void*){if(failDC)return nullptr;++liveDC;return new DC{&stock};}
int DeleteDC(HDC h){delete h;--liveDC;return 1;}
HFONT CreateFontW(int height,int,int,int,int weight,int,int,int,int,int,int,int,int,const wchar_t*name){
 assert(weight==FW_MEDIUM);
 ++createFontCalls;requested.emplace_back(name);heights.push_back(-height);if(failFont)return nullptr;
 bool available=std::wstring(name)==L"Segoe Fluent Icons"?fluent:mdl2;
 ++liveFont;return new Font{available?std::wstring(name):std::wstring(L"Substituted font"),-height};}
int DeleteObject(HFONT f){delete f;--liveFont;return 1;}
int DeleteObject(HBITMAP b){delete b;--liveBitmap;return 1;}
HBITMAP CreateDIBSection(HDC,const BITMAPINFO*info,int,void**pixels,void*,int){
 if(failDib)return nullptr;
 assert(info->bmiHeader.biWidth>0&&info->bmiHeader.biHeight<0&&info->bmiHeader.biBitCount==32);
 ++liveBitmap;auto b=new Bitmap;b->pixels.resize(static_cast<size_t>(info->bmiHeader.biWidth)*(-info->bmiHeader.biHeight));*pixels=b->pixels.data();return b;}
HBITMAP CreateBitmap(int,int,int,int,const void*){if(failMask)return nullptr;++liveBitmap;return new Bitmap;}
HICON CreateIconIndirect(const ICONINFO*info){if(failIcon)return nullptr;assert(info->fIcon&&info->hbmColor&&info->hbmMask);return new Icon{info->hbmColor->pixels};}
int DestroyIcon(HICON h){delete h;return 1;}
HGDIOBJ SelectObject(HDC dc,HGDIOBJ raw){if(failSelect)return HGDI_ERROR;auto old=dc->selected;dc->selected=static_cast<Font*>(raw);return old;}
int GetTextFaceW(HDC dc,int cap,wchar_t*out){std::wcsncpy(out,dc->selected->name.c_str(),cap-1);out[cap-1]=0;return static_cast<int>(std::wcslen(out)+1);}
int CompareStringOrdinal(const wchar_t*a,int,const wchar_t*b,int,int){return std::wcscmp(a,b)==0?CSTR_EQUAL:1;}
DWORD GetGlyphIndicesW(HDC dc,const wchar_t*text,int count,WORD*index,DWORD flags){
 assert(count==1&&flags==GGI_MARK_NONEXISTING_GLYPHS);lastCharacter=*text;
 if(failGlyph)return GDI_ERROR;
 *index=missingFluentGlyph&&dc->selected->name==L"Segoe Fluent Icons"?0xffff:static_cast<WORD>(*text);return 1;}
DWORD GetGlyphOutlineW(HDC dc,UINT,DWORD flags,GLYPHMETRICS*metric,DWORD bytes,void*out,const MAT2*matrix){
 ++outlineCalls;assert(flags==(GGO_GRAY8_BITMAP|GGO_GLYPH_INDEX)&&matrix->eM11.value==1&&matrix->eM22.value==1);
 if(failOutline)return GDI_ERROR;
 int font=dc->selected->px;metric->gmBlackBoxX=oversized?font+3:font/2;metric->gmBlackBoxY=oversized?font+2:(font*3)/4;
 DWORD stride=(metric->gmBlackBoxX+3u)&~3u, required=stride*metric->gmBlackBoxY;
 if(!out)return badBuffer?required-1:required;
 if(bytes<required)return GDI_ERROR;
 auto pixels=static_cast<BYTE*>(out);std::fill(pixels,pixels+required,0);
 if(!emptyPixels){pixels[0]=64;pixels[1]=32;pixels[2]=48;pixels[stride]=16;}return required;
}
namespace TharaNav {
constexpr unsigned ToolbarCount=9;
#include "WindowsFontGlyphImpl.inc"
unsigned ModernIconAlpha(unsigned,int x,int y,int){++fallbackCalls;return x==1&&y==1?255:0;}
#include "WindowsFontIconImpl.inc"
}
void reset(){requested.clear();heights.clear();createFontCalls=0;outlineCalls=0;lastCharacter=0;fallbackCalls=0;fluent=mdl2=true;missingFluentGlyph=failDC=failFont=failSelect=failGlyph=failOutline=badBuffer=emptyPixels=oversized=failDib=failMask=failIcon=false;assert(liveDC==0&&liveFont==0&&liveBitmap==0);}
int main(){using namespace TharaNav;std::vector<BYTE> alpha;
 const wchar_t expected[]={0xE8C8,0xE77F,0xE8C6,0xE74D,0xE8AC,0xE72C,0xE8F4,0xE8B3,0xE8A9};
 for(unsigned i=0;i<9;++i){reset();assert(WindowsFontGlyph(i,16,alpha));assert(requested.size()==1&&requested[0]==L"Segoe Fluent Icons"&&lastCharacter==expected[i]);assert(alpha.size()==256&&alpha[2*16+4]==255&&alpha[2*16+5]==128&&alpha[3*16+4]==64&&alpha[0]==0);assert(liveDC==0&&liveFont==0);}
 reset();fluent=false;assert(WindowsFontGlyph(0,16,alpha));assert(requested.size()==2&&requested[1]==L"Segoe MDL2 Assets"&&liveDC==0&&liveFont==0);
 reset();missingFluentGlyph=true;assert(WindowsFontGlyph(3,16,alpha));assert(requested.size()==2&&requested[1]==L"Segoe MDL2 Assets"&&lastCharacter==0xE74D);
 reset();fluent=mdl2=false;assert(!WindowsFontGlyph(0,16,alpha)&&requested.size()==2&&liveDC==0&&liveFont==0);
 reset();assert(!WindowsFontGlyph(9,16,alpha)&&!WindowsFontGlyph(0,7,alpha)&&!WindowsFontGlyph(0,257,alpha)&&requested.empty());
 // The simulated Copy glyph fits at 16 pixels and keeps its native coverage.
 reset();assert(WindowsFontGlyph(0,16,alpha));
 assert(heights.size()==1&&heights[0]==16&&alpha[2*16+4]==255&&alpha[2*16+5]==128&&alpha[2*16+6]==191&&alpha[3*16+4]==64);
 // Each remaining command simulates an oversized glyph. The retry fits within
 // size - 2 and boosts partial coverage; opaque and empty pixels stay bounded.
 for(unsigned i=1;i<7;++i){reset();oversized=true;assert(WindowsFontGlyph(i,16,alpha));
  assert(heights.size()==2&&heights[0]==16&&heights[1]==11);
  assert(alpha[1*16+1]==255&&alpha[1*16+2]==171&&alpha[1*16+3]==255&&alpha[2*16+1]==85&&alpha[1*16+4]==0);
  assert(liveDC==0&&liveFont==0);}
 reset();failGlyph=true;assert(!WindowsFontGlyph(0,16,alpha)&&liveDC==0&&liveFont==0);
 reset();failOutline=true;assert(!WindowsFontGlyph(0,16,alpha)&&liveDC==0&&liveFont==0);
 reset();badBuffer=true;assert(!WindowsFontGlyph(0,16,alpha)&&liveDC==0&&liveFont==0);
 reset();emptyPixels=true;assert(!WindowsFontGlyph(0,16,alpha)&&liveDC==0&&liveFont==0);
 reset();failSelect=true;assert(!WindowsFontGlyph(0,16,alpha)&&liveDC==0&&liveFont==0);
 reset();failFont=true;assert(!WindowsFontGlyph(0,16,alpha)&&liveDC==0&&liveFont==0);
 reset();failDC=true;assert(!WindowsFontGlyph(0,16,alpha)&&liveDC==0&&liveFont==0);
 for(int size:{16,20,24,32,40,48}){reset();assert(WindowsFontGlyph(6,size,alpha)&&alpha.size()==static_cast<size_t>(size*size));assert(liveDC==0&&liveFont==0);}
 // Exercise the actual icon construction, including pre-multiplied colors.
 reset();const COLORREF ink=0x00c89664u;HICON icon=DefaultIcon(0,16,ink);
 // Use Windows' returned glyph mask as-is; do not add stroke coverage.
 assert(icon&&fallbackCalls==0&&icon->pixels[2*16+4]==0xff6496c8u&&icon->pixels[2*16+5]==0x80324b64u);
 assert(icon->pixels[2*16+3]==0);
 DestroyIcon(icon);assert(liveDC==0&&liveFont==0&&liveBitmap==0);
 reset();fluent=mdl2=false;icon=DefaultIcon(0,16,ink);
 assert(icon&&fallbackCalls==256&&icon->pixels[17]==0xff6496c8u&&icon->pixels[0]==0);
 assert(icon->pixels[18]==0);
 DestroyIcon(icon);assert(liveDC==0&&liveFont==0&&liveBitmap==0);
 reset();failDib=true;assert(!DefaultIcon(0,16,ink)&&liveDC==0&&liveFont==0&&liveBitmap==0);
 reset();failMask=true;assert(!DefaultIcon(0,16,ink)&&liveDC==0&&liveFont==0&&liveBitmap==0);
 reset();failIcon=true;assert(!DefaultIcon(0,16,ink)&&liveDC==0&&liveFont==0&&liveBitmap==0);
 reset();assert(!DefaultIcon(9,16,ink)&&!DefaultIcon(0,7,ink)&&liveDC==0&&liveBitmap==0);
 puts("PASS unshrunk and boosted shrunk glyph coverage, font fallbacks, DPI sizing and GDI cleanup");
}
