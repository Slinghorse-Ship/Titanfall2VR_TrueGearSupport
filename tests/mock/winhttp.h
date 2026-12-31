#pragma once
#define TF2VR_MOCK_TRANSPORT 1
#include <atomic>
#include <cassert>
#include <string>
#include <thread>
#include <iostream>

using WINHTTP_WEB_SOCKET_BUFFER_TYPE = int;
enum {WINHTTP_ACCESS_TYPE_NO_PROXY, WINHTTP_OPTION_REDIRECT_POLICY_NEVER,
    WINHTTP_OPTION_REDIRECT_POLICY, WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET,
    WINHTTP_OPTION_WEB_SOCKET_CLOSE_TIMEOUT, WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE,
    WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE, WINHTTP_WEB_SOCKET_UTF8_FRAGMENT_BUFFER_TYPE};
inline std::atomic<int> registrations{};
inline std::atomic<bool> available{}, closed{}, blocked{}, fail{};
inline std::atomic<int> sends{}, attempts{};
inline void WinHttpCloseHandle(HINTERNET) {}
inline HINTERNET WinHttpOpen(const wchar_t*,int proxy,...) {
    assert(proxy==WINHTTP_ACCESS_TYPE_NO_PROXY);
    return &available;
}
inline bool WinHttpSetTimeouts(...) { return true; }
inline HINTERNET WinHttpConnect(HINTERNET,const wchar_t* host,int port,int) {
    assert(std::wstring(host)==L"127.0.0.1" && port==18233);
    return &available;
}
inline HINTERNET WinHttpOpenRequest(HINTERNET,const wchar_t*,const wchar_t* path,...) {
    assert(std::wstring(path)==L"/v1/tact/");
    return &available;
}
inline bool WinHttpSetOption(...) { return true; }
inline bool WinHttpSendRequest(...) { bool ok=available; ++attempts; return ok; }
inline bool WinHttpReceiveResponse(...) { return true; }
inline HINTERNET WinHttpWebSocketCompleteUpgrade(...) { closed=false; return &available; }
inline int WinHttpWebSocketReceive(...) {
    while (!closed) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    return 1;
}
inline void WinHttpWebSocketClose(...) { closed=true; }
inline int WinHttpWebSocketSend(HINTERNET,int type,char* data,DWORD len) {
    assert(type==WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE);
    if (std::string(data,len)==R"({"Method":"register_app","Body":"MTIzNzk3MDtUaXRhbmZhbGwy","ReqId":"1"})") {
        ++registrations;
        return 0;
    }
    ++sends;
    while (blocked) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    if (fail) return 1;
    std::cout << std::string(data,len) << '\n';
    return 0;
}
