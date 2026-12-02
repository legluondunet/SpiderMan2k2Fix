// Early loading for the verified local game; no game hooks or media changes.
#include "game_start.h"
#include <tlhelp32.h>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace fs=std::filesystem;
namespace {
void check(bool ok,const char* msg) {
    if(!ok)throw std::runtime_error(std::string(msg)+"; win32_error="+std::to_string(GetLastError()));
}
struct Handle {
    HANDLE value;
    explicit Handle(HANDLE h=nullptr):value(h){}
    Handle(const Handle&)=delete;
    ~Handle(){if(value && value!=INVALID_HANDLE_VALUE)CloseHandle(value);}
};
struct Module {
    HMODULE value;
    explicit Module(HMODULE h):value(h){}
    ~Module(){if(value)FreeLibrary(value);}
};
DWORD entry_rva(const fs::path& exe) {
    std::ifstream in(exe,std::ios::binary);
    IMAGE_DOS_HEADER dos{};
    in.read(reinterpret_cast<char*>(&dos),sizeof(dos));
    if(!in || dos.e_magic!=IMAGE_DOS_SIGNATURE || dos.e_lfanew<64 || dos.e_lfanew>1024*1024)
        throw std::runtime_error("Invalid PE DOS header");
    in.seekg(dos.e_lfanew);
    IMAGE_NT_HEADERS32 nt{};
    in.read(reinterpret_cast<char*>(&nt),sizeof(nt));
    if(!in || nt.Signature!=IMAGE_NT_SIGNATURE || nt.FileHeader.Machine!=IMAGE_FILE_MACHINE_I386 ||
       nt.OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR32_MAGIC ||
       !nt.OptionalHeader.AddressOfEntryPoint || nt.OptionalHeader.AddressOfEntryPoint>=nt.OptionalHeader.SizeOfImage)
        throw std::runtime_error("Invalid x86 PE entrypoint");
    return nt.OptionalHeader.AddressOfEntryPoint;
}
void put_byte(HANDLE process,void* address,unsigned char byte) {
    DWORD original=0;
    check(VirtualProtectEx(process,address,1,PAGE_EXECUTE_READWRITE,&original)!=FALSE,"Cannot protect entrypoint byte");
    SIZE_T written=0;
    bool ok=WriteProcessMemory(process,address,&byte,1,&written)!=FALSE && written==1;
    DWORD unused=0;
    bool restored=VirtualProtectEx(process,address,1,original,&unused)!=FALSE;
    check(ok && restored && FlushInstructionCache(process,address,1)!=FALSE,"Cannot write entrypoint byte");
}
// Stop at the actual executable entrypoint after the Windows loader has
// initialized imports. Restore the original byte and instruction pointer
// before detaching, leaving just the primary thread explicitly suspended.
void stop_at_entry(PROCESS_INFORMATION& p,DWORD rva,bool& debugging) {
    void* entry=nullptr;
    unsigned char original=0;
    bool armed=false,system_break=false;
    const auto deadline=GetTickCount64()+30000;
    for(;;) {
        auto now=GetTickCount64();
        check(now<deadline,"Timed out waiting for executable entrypoint");
        DEBUG_EVENT e{};
        check(WaitForDebugEvent(&e,static_cast<DWORD>(deadline-now))!=FALSE,"Cannot wait for startup debug event");
        DWORD disposition=DBG_CONTINUE;
        bool at_entry=false,exited=false;
        try {
            if(e.dwDebugEventCode==CREATE_PROCESS_DEBUG_EVENT) {
                if(e.u.CreateProcessInfo.hFile)CloseHandle(e.u.CreateProcessInfo.hFile);
                entry=reinterpret_cast<void*>(reinterpret_cast<std::uintptr_t>(e.u.CreateProcessInfo.lpBaseOfImage)+rva);
                SIZE_T read=0;
                check(ReadProcessMemory(p.hProcess,entry,&original,1,&read)!=FALSE && read==1 && original!=0xcc,
                      "Cannot read original executable entrypoint");
                put_byte(p.hProcess,entry,0xcc);armed=true;
            } else if(e.dwDebugEventCode==LOAD_DLL_DEBUG_EVENT) {
                if(e.u.LoadDll.hFile)CloseHandle(e.u.LoadDll.hFile);
            } else if(e.dwDebugEventCode==EXCEPTION_DEBUG_EVENT) {
                const auto& ex=e.u.Exception.ExceptionRecord;
                disposition=DBG_EXCEPTION_NOT_HANDLED;
                if(ex.ExceptionCode==EXCEPTION_BREAKPOINT && e.u.Exception.dwFirstChance) {
                    if(armed && e.dwThreadId==p.dwThreadId && ex.ExceptionAddress==entry) {
                        put_byte(p.hProcess,entry,original);armed=false;
                        CONTEXT context{};context.ContextFlags=CONTEXT_CONTROL;
                        check(GetThreadContext(p.hThread,&context)!=FALSE,"Cannot read primary thread context");
                        context.Eip=static_cast<DWORD>(reinterpret_cast<std::uintptr_t>(entry));
                        check(SetThreadContext(p.hThread,&context)!=FALSE,"Cannot restore entrypoint instruction pointer");
                        check(SuspendThread(p.hThread)!=DWORD(-1),"Cannot suspend primary thread");
                        disposition=DBG_CONTINUE;at_entry=true;
                    } else if(!system_break) {
                        system_break=true;disposition=DBG_CONTINUE;
                    }
                }
            } else if(e.dwDebugEventCode==EXIT_PROCESS_DEBUG_EVENT) {
                exited=true;
                std::cout<<"early_game_exit_code="<<e.u.ExitProcess.dwExitCode<<"\n";
            }
        } catch(...) {
            // The caller terminates the child. Do not leave an event pending.
            TerminateProcess(p.hProcess,1);
            ContinueDebugEvent(e.dwProcessId,e.dwThreadId,disposition);
            throw;
        }
        check(ContinueDebugEvent(e.dwProcessId,e.dwThreadId,disposition)!=FALSE,"Cannot continue startup debug event");
        if(exited){debugging=false;throw std::runtime_error("Process exited before runtime initialization");}
        if(at_entry) {
            check(DebugActiveProcessStop(p.dwProcessId)!=FALSE,"Cannot detach startup debugger");
            debugging=false;
            return;
        }
    }
}
std::uintptr_t remote_system_proc(DWORD pid,FARPROC proc) {
    HMODULE local=nullptr;
    check(proc && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                  reinterpret_cast<LPCWSTR>(proc),&local)!=FALSE,"Cannot locate loader export module");
    wchar_t path[32768]{};
    auto n=GetModuleFileNameW(local,path,32768);
    check(n>0 && n<32768,"Cannot locate loader module filename");
    const auto name=fs::path(std::wstring(path,n)).filename().wstring();
    const auto offset=reinterpret_cast<std::uintptr_t>(proc)-reinterpret_cast<std::uintptr_t>(local);
    HANDLE snapshot=INVALID_HANDLE_VALUE;
    for(unsigned attempt=0;attempt<8;++attempt) {
        snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE,pid);
        if(snapshot!=INVALID_HANDLE_VALUE || GetLastError()!=ERROR_BAD_LENGTH)break;
        Sleep(10);
    }
    Handle snap(snapshot);
    check(snapshot!=INVALID_HANDLE_VALUE,"Cannot enumerate initialized game modules");
    MODULEENTRY32W entry{};entry.dwSize=sizeof(entry);
    check(Module32FirstW(snapshot,&entry)!=FALSE,"Cannot read first game module");
    do {
        if(_wcsicmp(entry.szModule,name.c_str())==0) {
            check(offset<entry.modBaseSize,"Loader export outside remote module");
            return reinterpret_cast<std::uintptr_t>(entry.modBaseAddr)+offset;
        }
    } while(Module32NextW(snapshot,&entry));
    throw std::runtime_error("Loader system module not found in game");
}
DWORD call_thread(HANDLE process,std::uintptr_t address,void* parameter) {
    Handle thread(CreateRemoteThread(process,nullptr,0,reinterpret_cast<LPTHREAD_START_ROUTINE>(address),
                                     parameter,0,nullptr));
    check(thread.value!=nullptr,"Cannot initialize bundled game runtime");
    check(WaitForSingleObject(thread.value,30000)==WAIT_OBJECT_0,"Runtime initialization timed out");
    DWORD result=0;
    check(GetExitCodeThread(thread.value,&result)!=FALSE,"Cannot read runtime initialization result");
    return result;
}
void load_runtime(PROCESS_INFORMATION& p,const fs::path& dll) {
    Module module(LoadLibraryExW(dll.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32));
    check(module.value!=nullptr,"Cannot inspect bundled runtime export");
    auto init=GetProcAddress(module.value,"SpiderMan2k2FixRuntimeInitialize");
    if(!init)init=GetProcAddress(module.value,"_SpiderMan2k2FixRuntimeInitialize@4");
    if(!init)init=GetProcAddress(module.value,"SpiderMan2k2FixRuntimeInitialize@4");
    check(init!=nullptr,"Bundled runtime initializer not exported");
    const auto offset=reinterpret_cast<std::uintptr_t>(init)-reinterpret_cast<std::uintptr_t>(module.value);
    const auto loader=remote_system_proc(p.dwProcessId,GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"LoadLibraryW"));
    const auto path=dll.wstring();
    const SIZE_T bytes=(path.size()+1)*sizeof(wchar_t);
    auto remote=VirtualAllocEx(p.hProcess,nullptr,bytes,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    check(remote!=nullptr,"Cannot allocate game runtime filename");
    SIZE_T written=0;
    check(WriteProcessMemory(p.hProcess,remote,path.c_str(),bytes,&written)!=FALSE && written==bytes,
          "Cannot pass bundled runtime filename");
    const DWORD base=call_thread(p.hProcess,loader,remote);
    check(VirtualFreeEx(p.hProcess,remote,0,MEM_RELEASE)!=FALSE,"Cannot release runtime filename");
    check(base!=0,"Game failed to load bundled fix.dll");
    check(call_thread(p.hProcess,static_cast<std::uintptr_t>(base)+offset,nullptr)==1,
          "Game runtime initializer failed");
}
}

DWORD start_with_runtime(const fs::path& exe,const fs::path& dll,const fs::path& cwd,const std::wstring& suffix) {
    const auto rva=entry_rva(exe);
    STARTUPINFOW startup{};startup.cb=sizeof(startup);
    PROCESS_INFORMATION process{};
    auto command=L"\""+exe.wstring()+L"\""+suffix;
    check(CreateProcessW(exe.c_str(),command.data(),nullptr,nullptr,FALSE,DEBUG_ONLY_THIS_PROCESS,nullptr,cwd.c_str(),
                         &startup,&process)!=FALSE,"Cannot start game process");
    Handle ph(process.hProcess),th(process.hThread);
    bool debugging=true;
    try {
        std::cout<<"game_process_started=1\n"<<std::flush;
        stop_at_entry(process,rva,debugging);
        std::cout<<"game_entrypoint_reached=1\n"<<std::flush;
        load_runtime(process,dll);
        std::cout<<"runtime_loaded_in_game=1\nruntime_initialized=1\n"<<std::flush;
        check(ResumeThread(process.hThread)==1,"Cannot resume original game entrypoint");
        check(WaitForSingleObject(process.hProcess,INFINITE)==WAIT_OBJECT_0,"Cannot wait for game exit");
        DWORD code=0;
        check(GetExitCodeProcess(process.hProcess,&code)!=FALSE,"Cannot read game exit status");
        return code;
    } catch(...) {
        TerminateProcess(process.hProcess,1);
        if(debugging)DebugActiveProcessStop(process.dwProcessId);
        WaitForSingleObject(process.hProcess,5000);
        throw;
    }
}
