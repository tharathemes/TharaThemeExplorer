#include <cassert>
#include <cstdlib>
#include <cstdio>
#include <cwchar>
#include <string>
using DWORD=unsigned;using LSTATUS=long;
constexpr int ERROR_SUCCESS=0,ERROR_FILE_NOT_FOUND=2,ERROR_MORE_DATA=234;
constexpr DWORD RRF_RT_REG_SZ=2,RRF_RT_REG_EXPAND_SZ=4,RRF_NOEXPAND=0x10000000;
using HKEY=int;constexpr HKEY HKEY_LOCAL_MACHINE=1,HKEY_CURRENT_USER=2;
std::wstring buildValue,firstValue,secondValue;bool haveBuild=true,haveFirst=false,haveSecond=false;
LSTATUS RegGetValueW(HKEY hive,const wchar_t *path,const wchar_t *name,DWORD flags,void*,void *out,DWORD*bytes)
{
 if((flags&RRF_RT_REG_EXPAND_SZ)&&!(flags&RRF_NOEXPAND))return 87;
 const std::wstring *value=nullptr;
 if(hive==HKEY_LOCAL_MACHINE&&name&&std::wstring(name)==L"CurrentBuild"&&haveBuild)value=&buildValue;
 if(hive==HKEY_CURRENT_USER&&std::wstring(path).find(L"{2aa9162e")!=std::wstring::npos&&haveFirst)value=&firstValue;
 if(hive==HKEY_CURRENT_USER&&std::wstring(path).find(L"{6480100b")!=std::wstring::npos&&haveSecond)value=&secondValue;
 if(!value)return ERROR_FILE_NOT_FOUND;
 DWORD length=static_cast<DWORD>((value->size()+1)*sizeof(wchar_t));
 if(*bytes<length)return ERROR_MORE_DATA;
 std::wmemcpy(static_cast<wchar_t*>(out),value->c_str(),value->size()+1);*bytes=length;return ERROR_SUCCESS;
}
#include "LayoutDetectionImpl.inc"
int main(){
 buildValue=L"19045";assert(!IsModernExplorerLayout());
 buildValue=L"21996";assert(IsModernExplorerLayout());
 buildValue=L"26100";assert(IsModernExplorerLayout());
 haveFirst=true;firstValue=L"";assert(!IsModernExplorerLayout());
 haveFirst=false;haveSecond=true;secondValue=L"";assert(!IsModernExplorerLayout());
 secondValue=L"a different module";assert(IsModernExplorerLayout());
 buildValue=L"not-a-build";assert(!IsModernExplorerLayout());
 buildValue=L"26100invalid";assert(!IsModernExplorerLayout());
 haveBuild=false;assert(!IsModernExplorerLayout());
 puts("PASS Windows 10/11 layout detection and classic override handling");
}
