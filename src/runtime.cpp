// Minimal runtime ABI. No hooks, process modifications or logging yet.
#include <windows.h>
extern "C" unsigned __cdecl SpiderMan2k2FixRuntimeAbi() { return 1; }
BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID) { return TRUE; }
