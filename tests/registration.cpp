// Real local Player smoke test. Only registers the game. No effect messages.
#define WIN32_LEAN_AND_MEAN
#include "player.h"
#include <iostream>
#include <chrono>
#include <cassert>
int main() {
    using namespace std::chrono_literals;
    assert(tg::Player::reply(R"({"Result":"b2s=","Method": "register_app"})")==1);
    assert(tg::Player::reply(R"({"Method":"register_app","Result":"bm8="})")==-1);
    assert(tg::Player::reply(R"({"Method":"other","Result":"b2s="})")==0);
    for(int i=1;i<=2;++i){
        tg::Player p;
        if(!p.connect()) return 2;
        for(int t=0;t<150 && p.connected() && !p.status();++t) std::this_thread::sleep_for(20ms);
        std::cout << "session=" << i << " register_app 1237970 Titanfall2 result=" << (p.status()==1?"ok":"unconfirmed") << std::endl;
        if(p.status()!=1) return 3;
    }
}
