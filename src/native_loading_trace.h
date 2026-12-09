#pragma once
// Development-only diagnostic for the verified game child started by this
// launcher. No attaching to existing processes, breakpoints, memory writes,
// register access, or collecting arbitrary debug strings.
#include "native_loading_messages.h"
#include <windows.h>
#include <ostream>

class NativeLoadingTrace {
    struct Record {std::uint64_t tick=0;native_loading_messages::Message message{};};
    std::array<Record,128> records_{};
    std::size_t count_=0;
    unsigned dropped_=0,errors_=0;
    bool initial_break_=false,exited_=false;
public:
    // Called on the same thread that explicitly created this verified game
    // with DEBUG_ONLY_THIS_PROCESS. The window observer runs independently.
    bool collect(DWORD pid) noexcept {
        HANDLE child=nullptr; // debugger event handle, closed by Windows
        if(!DebugSetProcessKillOnExit(FALSE))++errors_;
        for(;;) {
            DEBUG_EVENT event{};
            if(!WaitForDebugEvent(&event,100)) {
                if(GetLastError()==ERROR_SEM_TIMEOUT)continue;
                ++errors_;break;
            }
            DWORD status=DBG_CONTINUE;
            if(event.dwDebugEventCode==CREATE_PROCESS_DEBUG_EVENT) {
                if(event.u.CreateProcessInfo.hFile)CloseHandle(event.u.CreateProcessInfo.hFile);
                if(event.dwProcessId==pid)child=event.u.CreateProcessInfo.hProcess;
            } else if(event.dwDebugEventCode==LOAD_DLL_DEBUG_EVENT) {
                if(event.u.LoadDll.hFile)CloseHandle(event.u.LoadDll.hFile);
            } else if(event.dwDebugEventCode==EXCEPTION_DEBUG_EVENT) {
                // Consume only the OS's initial loader breakpoint. Forward
                // all subsequent exceptions to the normal game handlers.
                status=DBG_EXCEPTION_NOT_HANDLED;
                if(event.dwProcessId==pid&&!initial_break_&&
                   event.u.Exception.dwFirstChance&&
                   event.u.Exception.ExceptionRecord.ExceptionCode==EXCEPTION_BREAKPOINT) {
                    initial_break_=true;status=DBG_CONTINUE;
                }
            } else if(event.dwDebugEventCode==OUTPUT_DEBUG_STRING_EVENT&&event.dwProcessId==pid&&child) {
                const auto& info=event.u.DebugString;
                // The verified native format is ANSI. Read only the
                // OS-described output-string buffer, up to 128 bytes.
                char buffer[128]{};
                if(!info.fUnicode&&info.nDebugStringLength&&
                   info.nDebugStringLength<=sizeof(buffer)&&info.lpDebugStringData) {
                    SIZE_T got=0;
                    if(ReadProcessMemory(child,info.lpDebugStringData,buffer,
                          info.nDebugStringLength,&got)&&got==info.nDebugStringLength) {
                        auto parsed=native_loading_messages::parse({buffer,got});
                        if(parsed.valid) {
                            if(count_<records_.size())records_[count_++]={GetTickCount64(),parsed};
                            else ++dropped_;
                        }
                    } else ++errors_;
                }
            }
            const bool exiting=event.dwProcessId==pid&&event.dwDebugEventCode==EXIT_PROCESS_DEBUG_EVENT;
            if(!ContinueDebugEvent(event.dwProcessId,event.dwThreadId,status)){++errors_;break;}
            if(exiting){exited_=true;return true;}
        }
        // On an observer failure release only our own launched game.
        // Never attach or detach an unrelated process.
        if(!DebugActiveProcessStop(pid)){++errors_;return false;}
        return true;
    }
    void report(std::ostream& out) const {
        for(std::size_t i=0;i<count_;++i) {
            const auto& r=records_[i];
            out<<"native_loading_phase="<<native_loading_messages::phases[r.message.phase].id
               <<" tick_ms="<<r.tick<<" reported_us="<<r.message.microseconds<<"\n";
        }
        out<<"native_loading_trace_summary records="<<count_<<" dropped="<<dropped_
           <<" errors="<<errors_<<" exit_observed="<<exited_
           <<" source=game_debug_messages_only\n";
    }
};
