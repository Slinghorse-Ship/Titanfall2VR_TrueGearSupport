#pragma once
#include <windows.h>
#include <winhttp.h>
#include <atomic>
#include <thread>
#include <string>
#include "effects.h"

namespace tg {
class Player {
    struct Handle {
        HINTERNET value = nullptr;
        ~Handle() { if (value) WinHttpCloseHandle(value); }
    };
    Handle session, connection, socket;
    std::thread reader;
    std::atomic<bool> alive{false};
    std::atomic<int> registration{0};

public:
    // Per WebSocket session, independent of the Shake queue and OpenXR.
    static std::string hello() {
        return R"({"Method":"register_app","Body":")" + base64("1237970;Titanfall2") + R"(","ReqId":"1"})";
    }
    // The local Player returns {"Method":"register_app","Result":"b2s="}.
    // Only an explicit base64 "ok" confirms registration. Never infer motor state.
    static int reply(std::string msg) {
        bool quoted=false, escaped=false;
        size_t out=0;
        for(char c:msg) {
            if (!quoted && (c==' ' || c=='\n' || c=='\r' || c=='\t')) continue;
            msg[out++]=c;
            if (escaped) escaped=false;
            else if (quoted && c=='\\') escaped=true;
            else if (c=='"') quoted=!quoted;
        }
        msg.resize(out);
        if (quoted || msg.empty() || msg.front()!='{' || msg.back()!='}' ||
            msg.find(R"("Method":"register_app")")==std::string::npos) return 0;
        return msg.find(R"("Result":"b2s=")")==std::string::npos ? -1 : 1;
    }
    int status() const { return registration.load(); }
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
        auto packet=hello();
        if (!send(packet)) { alive=false; return false; }
        reader = std::thread([this] {
            char buffer[2048];
            DWORD size;
            WINHTTP_WEB_SOCKET_BUFFER_TYPE type;
            std::string message;
            bool skip=false;
            while (alive && !WinHttpWebSocketReceive(socket.value,buffer,sizeof(buffer),&size,&type)
                   && type != WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE) {
                if (registration.load()!=0) continue;
                if (message.size()+size>8192) skip=true;
                if (!skip) message.append(buffer,size);
                if (type==WINHTTP_WEB_SOCKET_UTF8_FRAGMENT_BUFFER_TYPE) continue;
                if (!skip && type==WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE)
                    registration=reply(message);
                message.clear();
                skip=false;
            }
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
