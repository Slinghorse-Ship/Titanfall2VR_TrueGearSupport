#include "haptics.h"
#include "effects.h"
#include "player.h"
#include <cassert>
#include <cstring>
#include <atomic>
using namespace std::chrono_literals;
#ifdef _WIN32
extern "C" __declspec(dllimport) unsigned __stdcall timeBeginPeriod(unsigned);
extern "C" __declspec(dllimport) unsigned __stdcall timeEndPeriod(unsigned);
struct FrameTimer {
    FrameTimer() { timeBeginPeriod(1); }
    ~FrameTimer() { timeEndPeriod(1); }
};
#endif
namespace logging {
void Warn(const char*,...) {}
std::atomic<int> full{}, stale{};
void Info(const char* fmt,...) {
    if (std::strstr(fmt,"queue_full")) ++full;
    if (std::strstr(fmt,"stale_or_cancelled")) ++stale;
}
}
template<class F> void until(F ready) {
    for (int i=0;i<3000 && !ready();++i) std::this_thread::sleep_for(1ms);
    assert(ready());
}
int main(int argc, char** argv) {
#ifdef _WIN32
    FrameTimer timing;
#endif
    using namespace feedback;
    if (argc==2 && std::string(argv[1])=="--short-xr") {
        available=true;
        StartPlayer();
        until(Online);
        for (int i=0;i<10;++i) {
            Controller(1,.12f,27);
            Controller(2,.16f,27);
            std::this_thread::sleep_for(14ms);
            StopController(3);
            std::this_thread::sleep_for(130ms);
        }
        assert(ClosePlayer());
        return 0;
    }
    if (argc==2 && std::string(argv[1])=="--observations") {
        SetControllerEnabled(false);
        available=true;
        StartPlayer();
        until(Online);
        std::string name;
        float gain,yaw,row;
        int count=0;
        while (std::cin >> name >> gain >> yaw >> row) {
            ClearPending(); // Distinct test cases, never replay an old queue.
            assert(Submit(name.c_str(),gain,yaw,row));
            ++count;
            until([&]{return sends==count;});
        }
        assert(count && std::cin.eof() && ClosePlayer());
        return 0;
    }
    if (argc==2 && std::string(argv[1])=="--overload") {
        available=true;
        StartPlayer();
        until(Online);
        blocked=true;
        assert(Submit("player_land"));
        until([]{return sends==1;});
        for (int i=0;i<50;++i) assert(Submit("heartbeat"));
        assert(logging::full==18);
        std::this_thread::sleep_for(155ms);
        blocked=false;
        until([]{return logging::stale==32;});
        assert(sends==1 && Submit("player_slide"));
        until([]{return sends==2;});
        assert(ClosePlayer());
        return 0;
    }
    if (argc==2 && std::string(argv[1])=="--burst") {
        available=true;
        StartPlayer();
        until(Online);
        const auto start=std::chrono::steady_clock::now();
        assert(Submit("player_slide"));
        for (int i=0;i<18;++i) {
            std::this_thread::sleep_until(start+std::chrono::microseconds(1000000*i/18));
            Controller(3,.8f,27);
            assert(Submit("recoil_automatic_r"));
        }
        until([]{return sends==19;});
        assert(ClosePlayer());
        return 0;
    }
    if (argc==2 && std::string(argv[1])=="--campaign") {
        available=true;
        StartPlayer();
        until(Online);
        int count=0;
        for (bool serverFirst : {false,true}) {
            for (auto key : {"player_killed","falling_die","titan_destroyed","player_dodge",
                            "timeshift_charge","grenade_store","player_jump","player_double_jump","player_land"}) {
                ClearPending();
                assert(Submit(key,1,0,0,serverFirst));
                assert(!Submit(key,1,0,0,!serverFirst));
                assert(!Submit(key,1,0,0,true));
                ++count;
                until([&]{return sends==count;});
            }
        }
        ClearPending();
        assert(Submit("explosion"));
        until([&]{return sends==count+1;});
        std::this_thread::sleep_for(13ms);
        assert(Submit("player_killed"));
        assert(!Submit("falling_die",1,0,0,true));
        assert(!Submit("player_killed",1,0,0,true));
        until([&]{return sends==count+2;});
        assert(ClosePlayer());
        return 0;
    }
    for (int i=1;i<argc;++i) {
        const std::string key = argv[i];
        for (auto gain : {.001f, .2f, .5f, 1.f, 2.f, 100.f}) {
            for (float duration : {.001f,.5f,1.f,1.5f,100.f}) {
                auto pattern = tg::map(key,gain,duration,0,0);
                assert(tg::peak(pattern)>=14);
                const bool full = key=="body_hit" || key=="player_killed" || key=="falling_die";
                assert(full ? tg::peak(pattern)==100 : tg::peak(pattern)<=90);
                assert(!tg::message(pattern,key).empty());
            }
        }
        auto msg=tg::message(tg::map(argv[i],1,1,0,0),argv[i]);
        assert(!msg.empty());
        std::cout << msg << '\n';
    }
    for (int bad : {-1,20,50,99,120})
        assert(tg::message({{0,55,50,{0}},{60,111,40,{bad}}},"impact").empty());
    assert(tg::message({{0,201,70,{0}}},"impact").empty());
    assert(tg::message({{0,55,70,{0}},{50,95,60,{1}}},"impact").empty());
    assert(tg::message({{0,55,70,{0}},{55,55,60,{1}}},"impact").empty());
    assert(tg::message({{0,55,70,{0,0}}},"impact").empty());
    assert(tg::message({{0,100,13,{0}}},"impact").empty());
    assert(tg::message({{0,100,100,{0}}},"controller_l").empty());
    assert(tg::message({{0,100,100,{0}}},"impact").empty());
    auto wave=tg::map("player_killed",1,1,0,0);
    assert(wave.size()==5 && !tg::message(wave,"player_killed").empty());
    for (auto key : {"body_hit","impact","controller_both","titan_destroyed"})
        assert(tg::message(wave,key).empty());
    auto over=wave;
    over[0].motors.push_back(1);
    assert(tg::message(over,"player_killed").empty());
    wave.pop_back();
    assert(tg::message(wave,"falling_die").empty());
    for (auto key : {"body_hit","player_killed","falling_die"}) {
        assert(!tg::message({{0,100,100,{0}}},key).empty());
        assert(tg::message({{0,100,101,{0}}},key).empty());
    }
    for (auto key : {"titan_unknown","draw_void_l","bad","reload_","recoil_fake_r"})
        assert(tg::map(key,1,1,0,0).empty());
    for (auto key : {"body_hit","player_killed","falling_die","impact","shield_damage","titan_hit","heartbeat","explosion"}) {
        assert(tg::map(key,0,1,0,0).empty());
        assert(tg::map(key,-1,1,0,0).empty());
    }
    assert(tg::map("enemy_footstep",.2f,1,0,0).front().strength==14);
    assert(tg::map("enemy_footstep",.6f,1,0,0).front().strength==42);
    assert(tg::map("explosion",.2f,1,0,0).front().strength==16);
    assert(tg::map("explosion",.5f,1,0,0).front().strength==40);
    for (auto key : {"charge_rifle_l","charge_rifle_r","charge_railgun"}) {
        assert(tg::map(key,0,1,0,0).empty());
        for (auto fraction : {.001f,.25f,.5f,.75f,1.f,1.1f}) {
            auto charge = tg::map(key,fraction,1,0,0);
            assert(tg::peak(charge)==14+std::round(66*std::min(fraction,1.f)));
            assert(charge.back().end==80);
        }
    }
    auto front=tg::map("impact",1,1,0,0);
    auto back=tg::map("impact",1,1,180,0);
    assert(tg::message(front,"impact")!=tg::message(back,"impact"));
    assert(tg::message(front,"bad-name").empty());
    // Clockwise on the back of a drawing is ambiguous. Check the actual
    // wearer-relative pairs independently for every sector and row.
    const std::vector<int> pairs[] = {{2,1},{1,0},{0,100},{100,101},
                                      {101,102},{102,103},{103,3},{3,2}};
    for (int row=0; row<5; ++row) {
        for (int sector=0; sector<8; ++sector) {
            auto expected = pairs[sector];
            for (int& motor : expected) motor += row*4;
            for (int turn : {-360,0,360}) {
                auto p = tg::map("impact",1,1,45*sector+turn,(2-row)*.25f);
                for (auto& t : p) assert(t.motors==expected);
                assert(tg::map("body_hit",1,1,45*sector+turn,(2-row)*.25f).front().motors==expected);
            }
            for (auto key : {"explosion", "titanfall", "enemy_footstep"}) {
                auto p = tg::map(key,1,1,45*sector,(2-row)*.25f);
                assert(p.front().motors.size()==4 && p.front().motors[1]==expected[0] && p.front().motors[2]==expected[1]);
                assert(!tg::message(p,key).empty());
            }
        }
    }
    auto stomp = tg::map("enemy_footstep",1,1,180,-.5f);
    assert(tg::peak(stomp)==70 && stomp.back().end==105);
    assert(stomp.front().motors==std::vector<int>({116,117,118,119}));
    StartPlayer();
    until([]{return attempts>=1;});
    assert(!Submit("heartbeat"));
    available=true;
    until(Online);
    assert(!Submit(nullptr));
    assert(!Submit("impact",0));
    assert(!Submit("impact",1,NAN));
    assert(!Submit("impact",1,INFINITY));
    blocked=true;
    assert(Submit("IMPACT",10,180,.5f));
    until([]{return sends==1;});
    for (int i=0;i<50;++i) assert(Submit("heartbeat"));
    ClearPending();
    blocked=false;
    std::this_thread::sleep_for(40ms);
    assert(sends==1);
    closed=true;
    until([]{return !Online();});
    assert(!Submit("heartbeat"));
    until(Online);
    fail=true;
    assert(Submit("explosion"));
    until([]{return !Online();});
    fail=false;
    until(Online);
    assert(sends==2);
    assert(Submit("player_killed"));
    assert(!Submit("falling_die")); // Same incident, delivered by both scripts.
    until([]{return sends==3;});
    ClearPending(); // Start a new life without waiting for the cooldown.
    assert(Submit("falling_die"));
    assert(!Submit("player_killed"));
    until([]{return sends==4;});
    assert(Submit("zipline"));
    until([]{return sends==5;});
    blocked=true;
    assert(Submit("reload_magazine_in_l"));
    until([]{return sends==6;});
    assert(!ClosePlayer());
    assert(!Submit("heartbeat"));
    blocked=false;
    assert(ClosePlayer() && ClosePlayer());
}
