#pragma once
namespace feedback {
    void StartPlayer();
    bool ClosePlayer(); // false means the host must retain the plugin
    bool Online();
    void ClearPending();
    bool Submit(const char* key, float gain=1.f, float yaw=0.f, float height=0.f,
                bool campaign=false);
}
