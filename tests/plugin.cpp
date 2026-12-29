// Northstar ABI host. All game and socket operations go to fakes.
#include "../src/northstar.cpp"
#include "player.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <cstdlib>
#include <vector>
#include <string>
using namespace std::chrono_literals;
namespace ns {
std::vector<Binding*> registered[2];
int64_t installStub(VM* vm, Binding* f, char flag) {
    assert(flag==1 && f->type==32);
    registered[vm->context].push_back(f);
    return 0;
}
const char* readText(void* stack,int32_t i) {assert(i==1);return static_cast<char*>(stack);}
float readNumber(void*,int32_t i) {assert(i>=2 && i<=4);return i==2 ? 1.f : 0.f;}
API resolve(int) {return {installStub,readText,readNumber};}
}
template<class F> void await(F ready) {
    for (int i=0;!ready() && i<2500;++i) std::this_thread::sleep_for(1ms);
    assert(ready());
}
int main() {
    int code=-1;
    assert(!CreateInterface("unknown",&code) && code==1);
    auto id=static_cast<ns::Identity*>(CreateInterface("PluginId001",&code));
    assert(id && std::string(id->text(0))=="TrueGear Support");
    assert(!code && id->number(0)==2 && std::string(id->text(2))=="TF2VR_TRUEGEAR");
    auto plugin=static_cast<ns::Lifecycle*>(CreateInterface("PluginCallbacks001",nullptr));
    assert(plugin);
    available=true;
    plugin->init(nullptr,nullptr,false);
    plugin->finalize();
    await(feedback::Online);
    ns::VM server{{},0}, client{{},1}, ui{{},2};
    for (auto vm : {&client,&ui,&server,&client}) plugin->created(vm);
    assert(ns::registered[0].size()==2 && ns::registered[1].size()==3);
    assert(std::string(ns::registered[1][2]->name)=="TG_SetOpenXR");
    for (auto& methods: ns::registered) {
        assert(std::string(methods[0]->name)=="TG_Play");
        assert(std::string(methods[1]->name)=="TG_Log");
    }
    assert(!plugin->unload());
    char death[]="player_killed", reset[]="falling_die", record[]="reset quick_death\nfake";
    char unknown[]="ability unknown mapped=", jump[]="player_jump";
    auto setting=ns::registered[1][2]->invoke;
    char off[]="off", on[]="on", invalid[]="bad";
    setting(off);
    setting(invalid);
    feedback::Controller(3,.8f,90);
    std::this_thread::sleep_for(50ms);
    assert(!sends);
    setting(on);
    auto campaign=ns::registered[0][0]->invoke;
    auto game=ns::registered[1][0]->invoke;
    ns::registered[0][1]->invoke(record);
    ns::registered[1][1]->invoke(unknown);
    campaign(death);
    campaign(reset);
    await([]{return sends==1;});
    game(jump);
    campaign(jump);
    game(jump);
    await([]{return sends==3;});
    feedback::Controller(3,.5f,70);
    plugin->destroying(&client);
    plugin->destroying(&server);
    assert(plugin->unload());
    namespace fs=std::filesystem;
    auto dir=fs::path(std::getenv("LOCALAPPDATA"))/"TF2VR-TrueGear"/"Logs";
    auto read=[&](const char* name) {
        std::ifstream in(dir/name);
        return std::string(std::istreambuf_iterator<char>(in),{});
    };
    auto trace=read("session.log");
    for (auto phrase:{"drop falling_die duplicate","reset quick_death_fake","drop player_jump duplicate",
                      "xr_setting enabled=0","xr_setting enabled=1","drop controller cooldown_or_game","Shake sent player_killed","plugin_end"})
        assert(trace.find(phrase)!=std::string::npos);
    assert(trace.find("Shake sent player_jump")!=trace.rfind("Shake sent player_jump"));
    assert(trace.find("Shake sent falling_die")==std::string::npos);
    setenv("TRUEGEAR_TRACE","0",1);
    assert(logging::Open());
    logging::Info("hidden");
    logging::Warn("warning");
    assert(logging::Close());
    assert(read("previous.log")==trace);
    assert(read("session.log").find("hidden")==std::string::npos);
    assert(read("session.log").find("warning")!=std::string::npos);
}
