#pragma once
#define _Printf_format_string_
using HMODULE = void*;
using HINTERNET = void*;
using DWORD = unsigned;

#include <cwchar>
#ifndef _WIN32
#define __declspec(x)
#define _wcsicmp wcscasecmp
#endif
constexpr int MAX_PATH = 260;
inline bool mockGame=false, mockControllerOff=false;
inline unsigned GetModuleFileNameW(void*,wchar_t* out,int) {
    std::wcscpy(out,mockGame ? L"C:\\test\\Titanfall2VRLauncher.exe" : L"C:\\other.exe");
    return unsigned(std::wcslen(out));
}
inline unsigned GetEnvironmentVariableW(const wchar_t* key, wchar_t* out,int) {
    if (std::wcscmp(key,L"TF2VR_OPENXR") &&
        (std::wcscmp(key,L"TRUEGEAR_NO_CONTROLLER_HAPTICS") || !mockControllerOff)) return 0;
    out[0]=L'1';
    return 1;
}

#include <mutex>
#include <cstring>
using SRWLOCK=std::mutex;
#define SRWLOCK_INIT {}
inline void AcquireSRWLockExclusive(SRWLOCK* l) { l->lock(); }
inline void ReleaseSRWLockExclusive(SRWLOCK* l) { l->unlock(); }
inline void AcquireSRWLockShared(SRWLOCK* l) { l->lock(); }
inline void ReleaseSRWLockShared(SRWLOCK* l) { l->unlock(); }
using MockProc = void(*)();
inline MockProc mockBind = nullptr;
inline bool mockLoaded = false;
inline unsigned mockReferences = 0;
inline bool GetModuleHandleExW(unsigned, const wchar_t* name, HMODULE* out) {
    if (!mockLoaded || std::wcscmp(name,L"TF2VR_OpenXRVibrations.dll")) return false;
    *out = &mockReferences;
    ++mockReferences;
    return true;
}
inline MockProc GetProcAddress(HMODULE module, const char* name) {
    return module==&mockReferences && !std::strcmp(name,"TF2VR_BindHapticsV1") ? mockBind : nullptr;
}
inline void FreeLibrary(HMODULE) { --mockReferences; }
