#include "effects.h"
#include "routes.h"
#include <cassert>
#include <iostream>
int main(int argc,char** argv){
    assert(argc==3);
    routes::load(argv[1]);
    std::ifstream input(argv[2]);
    auto catalog=nlohmann::json::parse(input);
    assert(routes::table.size()==114 && catalog["events"].size()==routes::table.size());
    auto now=std::chrono::steady_clock::now();
    for(auto& row:catalog["events"]){
        auto name=row.at("key").get<std::string>();
        assert(routes::table.count(name));
        for(int i=0;i<8;i++)for(int j=0;j<5;j++){
            auto p=tg::map(name,1,1,i*45.f,(j-2)*.5f);
            assert(!p.empty()&&!tg::message(p,name).empty());
        }
        auto p=tg::map(name,1,1,0,0);
        auto k=name;
        assert(routes::select(k,p,1,0,0,now));
        if(routes::table.at(name).cooldown)assert(!routes::select(k,p,1,0,0,now));
        assert(routes::select(k,p,1,0,0,now+std::chrono::seconds(61)));
    }
    std::cout<<"114 routes, 4560 renderings and cooldowns OK\n";
}
