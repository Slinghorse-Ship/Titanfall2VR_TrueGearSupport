#pragma once
#include "json.hpp"
#include <fstream>
#include <filesystem>
#include <map>
#include <chrono>
#include <string>
namespace routes {
struct Item {
    std::string effect;
    int gain;
    int cooldown;
    std::chrono::steady_clock::time_point next{};
};
// The table is built before VM registration. Only the worker queue lock
// protects cooldown changes. The script thread never opens a file.
inline std::map<std::string,Item> table;
inline void load(const std::filesystem::path& path) {
    std::ifstream input(path);
    auto j=nlohmann::json::parse(input);
    if(j.at("app_id")!="1237970" || !j.at("routes").is_object()) throw std::runtime_error("appid/routes");
    std::map<std::string,Item> checked;
    const bool enabled=j.at("enabled").get<bool>();
    for(auto& [key,v]:j.at("routes").items()){
        auto uuid=v.at("uuid").get<std::string>();
        int gain=v.at("gain_percent").get<int>(), ms=v.at("cooldown_ms").get<int>();
        if(!j.at("routes").contains(uuid)||gain<0||gain>100||ms<0||ms>60000||
           tg::map(key,1,1,0,0).empty()||tg::map(uuid,1,1,0,0).empty()||
           tg::deathCue(key)!=tg::deathCue(uuid) || tg::fullStrength(key)!=tg::fullStrength(uuid))
            throw std::runtime_error("invalid route "+key);
        checked.emplace(key,Item{uuid,enabled&&v.at("enabled").get<bool>()?gain:0,ms});
    }
    table.swap(checked);
}
inline bool select(std::string& key, tg::Pattern& pattern, float gain, float angle, float height, std::chrono::steady_clock::time_point now){
    auto it=table.find(key);
    if(it==table.end())return false;
    auto& r=it->second;
    if(!r.gain||now<r.next)return false;
    if(key!=r.effect)pattern=tg::map(r.effect,gain,1.f,angle,height);
    if(pattern.empty())return false;
    for(auto& t:pattern)t.strength=std::max(tg::kMinimumStrength,(t.strength*r.gain+50)/100);
    r.next=now+std::chrono::milliseconds(r.cooldown);
    key=r.effect;
    return true;
}
}
