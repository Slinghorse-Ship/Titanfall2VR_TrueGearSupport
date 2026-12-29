#pragma once
#include <windows.h>
#include <winhttp.h>
#include <atomic>
#include <thread>
#include <string>

namespace tg {
class Player {
    struct Handle {
        HINTERNET value = nullptr;
        ~Handle() { if (value) WinHttpCloseHandle(value); }
    };
    Handle session, connection, socket;
    std::thread reader;
    std::atomic<bool> alive{false};

public:
    bool connect() {
        session.value = WinHttpOpen(L"TF2VR TrueGear", WINHTTP_ACCESS_TYPE_NO_PROXY,
                                    nullptr, nullptr, 0);
        if (!session.value || !WinHttpSetTimeouts(session.value,300,300,300,500)) return false;
        connection.value = WinHttpConnect(session.value,L"127.0.0.1",18233,0);
        if (!connection.value) return false;
        Handle request{WinHttpOpenRequest(connection.value,L"GET",L"/v1/tact/",
                                          nullptr,nullptr,nullptr,0)};
        DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
        if (!request.value ||
            !WinHttpSetOption(request.value,WINHTTP_OPTION_REDIRECT_POLICY,&policy,sizeof(policy)) ||
            !WinHttpSetOption(request.value,WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET,nullptr,0) ||
            !WinHttpSendRequest(request.value,nullptr,0,nullptr,0,0,0) ||
            !WinHttpReceiveResponse(request.value,nullptr)) return false;
        socket.value = WinHttpWebSocketCompleteUpgrade(request.value,0);
        DWORD timeout = 400;
        if (!socket.value || !WinHttpSetOption(socket.value,WINHTTP_OPTION_WEB_SOCKET_CLOSE_TIMEOUT,
                                                &timeout,sizeof(timeout))) return false;
        alive = true;
        reader = std::thread([this] {
            char buffer[2048];
            DWORD size;
            WINHTTP_WEB_SOCKET_BUFFER_TYPE type;
            while (alive && !WinHttpWebSocketReceive(socket.value,buffer,sizeof(buffer),&size,&type)
                   && type != WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE) {}
            alive = false;
        });
        return true;
    }
    bool connected() const { return alive; }
    bool send(std::string& data) {
        return alive && !WinHttpWebSocketSend(socket.value,WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE,
                                               data.data(),static_cast<DWORD>(data.size()));
    }
    ~Player() {
        alive = false;
        if (reader.joinable()) {
            WinHttpWebSocketClose(socket.value,1000,nullptr,0);
            reader.join();
        }
    }
};
}
