// Minimal runtime: explicit initialization outside the DLL loader lock.
#include <windows.h>
#include <filesystem>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>
namespace fs=std::filesystem;
static HMODULE self=nullptr;
extern "C" unsigned __cdecl SpiderMan2k2FixRuntimeAbi() { return 1; }

static bool write_runtime_log() {
    std::vector<wchar_t> path(32768);
    auto n=GetModuleFileNameW(self,path.data(),static_cast<DWORD>(path.size()));
    if(!n || n>=path.size())return false;
    auto root=fs::path(std::wstring(path.data(),n)).parent_path().parent_path();
    auto ini=root/L"SpiderMan2k2Fix.ini";
    if(GetPrivateProfileIntW(L"Debug",L"Log",0,ini.c_str())!=1)return true;

    std::ostringstream s;
    SYSTEMTIME now{};GetSystemTime(&now);
    auto ntdll=GetModuleHandleW(L"ntdll.dll");
    auto wine=ntdll?GetProcAddress(ntdll,"wine_get_version"):nullptr;
    s<<"SpiderMan2k2Fix runtime log schema=1\n"
     <<"utc="<<now.wYear<<"-"<<now.wMonth<<"-"<<now.wDay<<"T"<<now.wHour<<":"<<now.wMinute<<":"<<now.wSecond<<"Z\n"
     <<"runtime_abi=1\nruntime_initialized=1\nprocess_id="<<GetCurrentProcessId()
     <<"\nruntime_environment="<<(wine?"Wine":"Windows native")<<"\n";
    s<<"proton_environment_hint="<<(GetEnvironmentVariableW(L"STEAM_COMPAT_DATA_PATH",nullptr,0)>0?1:0)<<"\n";
    auto image=reinterpret_cast<const unsigned char*>(GetModuleHandleW(nullptr));
    if(!image)return false;
    auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<64 || dos->e_lfanew>1024*1024)return false;
    auto nt=reinterpret_cast<const IMAGE_NT_HEADERS32*>(image+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR32_MAGIC)return false;
    s<<std::hex<<"image_base=0x"<<reinterpret_cast<std::uintptr_t>(image)
     <<"\nentry_rva=0x"<<nt->OptionalHeader.AddressOfEntryPoint
     <<"\npe_timestamp=0x"<<nt->FileHeader.TimeDateStamp<<std::dec
     <<"\nimage_size="<<nt->OptionalHeader.SizeOfImage
     <<"\nd3d8_module_loaded="<<(GetModuleHandleW(L"d3d8.dll")?1:0)
     <<"\ndsound_module_loaded="<<(GetModuleHandleW(L"dsound.dll")?1:0)
     <<"\ndinput_module_loaded="<<(GetModuleHandleW(L"dinput.dll")?1:0)
     <<"\nengine_hooks=0\nmedia_checks_modified=0\n";
    auto log=root/L"SpiderMan2k2Fix.log";
    auto handle=CreateFileW(log.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,OPEN_ALWAYS,
                            FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(handle==INVALID_HANDLE_VALUE)return false;
    BY_HANDLE_FILE_INFORMATION info{};
    auto text=s.str();
    DWORD wrote=0;
    bool ok=GetFileInformationByHandle(handle,&info)!=FALSE &&
        !(info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY)) &&
        GetFileType(handle)==FILE_TYPE_DISK &&
        SetEndOfFile(handle)!=FALSE &&
        WriteFile(handle,text.data(),static_cast<DWORD>(text.size()),&wrote,nullptr)!=FALSE &&
        wrote==text.size() && FlushFileBuffers(handle)!=FALSE;
    CloseHandle(handle);
    return ok;
}
extern "C" __declspec(dllexport) DWORD WINAPI SpiderMan2k2FixRuntimeInitialize(void*) {
    try {return write_runtime_log()?1:0;} catch(...) {return 0;}
}
BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)self=instance;
    return TRUE;
}
