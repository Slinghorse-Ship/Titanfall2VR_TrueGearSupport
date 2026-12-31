#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
// Northstar V4 x64 ABI and public Squirrel entry points. See Northstar-LICENSE.txt
// and R2Northstar/NorthstarLauncher, primedev/plugins/interfaces and primedev/squirrel.
#include "haptics.h"
#include "log.h"
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace ns {
struct Identity {
    virtual const char* text(int i) {
        switch (i) {
            case 0: return "TrueGear Support";
            case 1: return "TrueGear";
            case 2: return "TF2VR_TRUEGEAR";
            default: return nullptr;
        }
    }
    virtual int64_t number(int i) { return i==0 ? 2 : 0; } // client process only
};
struct VM { std::byte reserved[60]; int32_t context; };
using Native = int32_t(*)(void*);
struct Binding {
    const char *name, *nativeName, *help, *result, *arguments;
    std::byte reserved[20];
    uint32_t type;
    std::byte storage[32];
    Native invoke;
};
static_assert(offsetof(VM,context)==60 && offsetof(Binding,type)==60);
static_assert(offsetof(Binding,invoke)==96 && sizeof(Binding)==104);

struct API {
    int64_t (*install)(VM*,Binding*,char);
    const char* (*stringAt)(void*,int32_t);
    float (*numberAt)(void*,int32_t);
};
API engine[2]{};
VM* owners[2]{};
#ifdef _WIN32
template<class T>
T entry(HMODULE module, uintptr_t offset) {
    auto ptr = reinterpret_cast<unsigned char*>(module)+offset;
    MEMORY_BASIC_INFORMATION region{};
    if (!VirtualQuery(ptr,&region,sizeof region) || region.AllocationBase!=module ||
        region.State!=MEM_COMMIT || region.Protect & PAGE_GUARD ||
        !(region.Protect & (PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)))
        return nullptr;
    return reinterpret_cast<T>(ptr);
}
API resolve(int context) {
    HMODULE mod = GetModuleHandleW(context ? L"client.dll" : L"server.dll");
    if (!mod) return {};
    return {entry<decltype(API::install)>(mod,context ? 0x108E0 : 0x1DD10),
            entry<decltype(API::stringAt)>(mod,context ? 0x60C0 : 0x60A0),
            entry<decltype(API::numberAt)>(mod,context ? 0x6100 : 0x60E0)};
}
#else
API resolve(int); // test host
#endif

// No arbitrary motor arrays, file paths or Player messages accepted from scripts.
template<int C>
int32_t effect(void* stack) noexcept {
    try {
        const auto& api=engine[C];
        auto name=api.stringAt(stack,1);
        if (name && std::strlen(name)<=48)
            feedback::Submit(name,api.numberAt(stack,2),
                                     api.numberAt(stack,3),api.numberAt(stack,4),C==0);
    } catch (...) { logging::Warn("event_failure vm=%d",C); }
    return 0;
}
template<int C>
int32_t trace(void* stack) noexcept {
    const char* input=engine[C].stringAt(stack,1);
    if (!input) return 0;
    char clean[161]{};
    for (size_t i=0; i<160 && input[i]; ++i) {
        unsigned char c=input[i];
        clean[i]=(c>=32 && c<127) ? char(c) : '_';
    }
    logging::Info("probe %s %s",C ? "client" : "campaign",clean);
    return 0;
}
int32_t setOpenXR(void* stack) noexcept {
    try {
        const auto value=engine[1].stringAt(stack,1);
        if (value && !std::strcmp(value,"off")) feedback::SetControllerEnabled(false);
        if (value && !std::strcmp(value,"on")) feedback::SetControllerEnabled(true);
    } catch (...) { logging::Warn("xr_setting_failed"); }
    return 0;
}
Binding table[2][2]{};
Binding controllerSetting{};
struct Lifecycle {
    virtual void init(HMODULE, const void*, bool) {
        logging::Open();
        logging::Info("plugin_start version=0.2.10 transport=register_app");
        feedback::StartPlayer();
    }
    virtual void finalize() {
        logging::Info("xr_bound active=%d",int(feedback::BindControllerLayer()));
    }
    virtual bool unload() {
        // Registered callbacks must stay callable until their VM is gone.
        if (owners[0] || owners[1]) { logging::Warn("unload_veto live_vm"); return false; }
        feedback::UnbindControllerLayer();
        if (!feedback::ClosePlayer()) return false;
        logging::Info("plugin_end");
        return logging::Close();
    }
    virtual void created(VM* vm) {
        if (!vm || unsigned(vm->context)>1) return;
        int c=vm->context;
        if (owners[c]) return;
        auto api=resolve(c);
        if (!api.install || !api.stringAt || !api.numberAt) {
            logging::Warn("vm_bind_failed vm=%d",c);
            return;
        }
        engine[c]=api;
        owners[c]=vm;
        auto& functions=table[c];
        functions[0]={"TG_Play","TG_Play","Queue named vibration","void",
            "string key, float level, float yaw, float row",{},32,{},c ? effect<1> : effect<0>};
        functions[1]={"TG_Log","TG_Log","Record a local diagnostic","void",
            "string message",{},32,{},c ? trace<1> : trace<0>};
        for (auto& f:functions) api.install(vm,&f,1);
        if (c==1) {
            controllerSetting={"TG_SetOpenXR","TG_SetOpenXR","Toggle controller forwarding","void",
                               "string state",{},32,{},setOpenXR};
            api.install(vm,&controllerSetting,1);
        }
        logging::Info("vm_bound vm=%d",c);
    }
    virtual void destroying(VM* vm) {
        for (int c=0;c<2;++c) if (vm && owners[c]==vm) {
            owners[c]=nullptr;
            feedback::ClearPending();
            logging::Info("vm_end vm=%d",c);
        }
    }
    virtual void loaded(HMODULE,const char*) {}
    virtual void frame() {}
};
Identity id;
Lifecycle plugin;
}
extern "C" __declspec(dllexport) void* CreateInterface(const char* name,int* status) {
    void* out=nullptr;
    if (name && !std::strcmp(name,"PluginId001")) out=&ns::id;
    if (name && !std::strcmp(name,"PluginCallbacks001")) out=&ns::plugin;
    if (status) *status=out ? 0 : 1;
    return out;
}
