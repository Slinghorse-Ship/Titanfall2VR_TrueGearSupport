#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include "haptics.h"
#include "log.h"
#include "player.h"
#include "routes.h"
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <cctype>


namespace {
using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;
struct Event {
    std::string key;
    tg::Pattern pattern;
    Clock::time_point created;
    unsigned generation;
};
std::mutex guard;
std::condition_variable wake;
std::deque<Event> queue;
std::thread* worker = nullptr;
bool stopping = true, online = false, exited = true;
unsigned generation = 0;

struct Movement {
    Clock::time_point at{};
    bool fromServer = false;
};
Movement jump, doubleJump, land;
Clock::time_point death{}, shield{}, blast{}, stomp{};
Clock::time_point titanLoss{}, dodge{}, windup{}, storeGrenade{};


void clearEvents() {
    queue.clear();
    jump = doubleJump = land = {};
    death = shield = blast = stomp = {};
    titanLoss = dodge = windup = storeGrenade = {};
}

void run() {
    try {
        bool warned = false;
        for (;;) {
            {
                std::lock_guard lock(guard);
                if (stopping) break;
            }
            {
                tg::Player player;
                if (player.connect()) {
                    logging::Info("TrueGear Player connected");
                    logging::Info("register_app sent appid=1237970 game=Titanfall2");
                    const auto registerDeadline=Clock::now()+3500ms;
                    bool acknowledged=false, timedOut=false;
                    warned = false;
                    std::unique_lock lock(guard);
                    online = true;
                    while (!stopping && player.connected()) {
                        if (!acknowledged) {
                            int status=player.status();
                            if (status!=0) {
                                acknowledged=true;
                                logging::Info("register_app appid=1237970 result=%s",status==1?"ok":"unconfirmed");
                            } else if (!timedOut && Clock::now()>=registerDeadline) {
                                timedOut=true;
                                logging::Warn("register_app appid=1237970 timeout; direct Shake remains enabled");
                            }
                        }
                        auto deadline = Clock::now() + 25ms;
                        if (queue.empty()) wake.wait_until(lock, deadline);
                        if (stopping || !player.connected()) break;

                        if (queue.empty()) continue;
                        Event event = std::move(queue.front());
                        queue.pop_front();
                        lock.unlock();
                        auto data = tg::message(event.pattern, event.key);
                        lock.lock();
                        if (stopping || event.generation != generation || data.empty()
                            || Clock::now()-event.created > 100ms) {
                            logging::Info("drop %s stale_or_cancelled",event.key.c_str());
                            continue;
                        }
                        // Never hold the game-thread lock across I/O. Only one
                        // bounded pattern may be in flight when ClearPending returns.
                        lock.unlock();
                        auto started = Clock::now();
                        bool sent = player.send(data);
                        auto delay = std::chrono::duration_cast<std::chrono::milliseconds>(started-event.created).count();
                        auto cost = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-started).count();
                        if (!sent) logging::Warn("drop %s send_failed", event.key.c_str());
                        if (sent) {
                            std::string stages;
                            for (const auto& t : event.pattern) {
                                stages += " [" + std::to_string(t.start) + "-" + std::to_string(t.end)
                                    + "@" + std::to_string(t.strength) + ":";
                                for (int n : t.motors) stages += " " + std::to_string(n);
                                stages += "]";
                            }
                            logging::Info("Shake sent %s strength=%d ms=%d tracks=%d queued_ms=%lld send_ms=%lld%s",
                                event.key.c_str(), tg::peak(event.pattern), event.pattern.back().end,
                                int(event.pattern.size()), (long long)delay, (long long)cost, stages.c_str());
                        }
                        lock.lock();
                        if (!sent) break;
                    }
                    logging::Info("disconnect queued=%zu",queue.size());
                    online = false;
                    clearEvents();
                }
            }
            std::unique_lock lock(guard);
            if (stopping) break;
            if (!warned) {
                lock.unlock();
                logging::Warn("TrueGear Player offline, dropping events and retrying");
                warned = true;
                lock.lock();
            }
            wake.wait_for(lock,1s,[]{ return stopping; });
        }
    } catch (...) {
        logging::Warn("TrueGear worker failed, output disabled");
    }
    std::lock_guard lock(guard);
    online = false;
    clearEvents();
    exited = true;
    wake.notify_all();
}
}

namespace feedback {
void StartPlayer() {
    std::lock_guard lock(guard);
    try {
        wchar_t path[32768]{};
        auto length=GetModuleFileNameW(nullptr,path,32768);
        if(!length || length>=32768) throw std::runtime_error("host path");
        auto root=std::filesystem::path(path).parent_path();
        routes::load(root/L"TF2VR/plugins/TrueGear/titanfall2-truegear.json");
        logging::Info("routes loaded=%zu",routes::table.size());
    } catch (...) {logging::Warn("invalid route config; playback disabled"); return;}

    if (worker) return;
    stopping = exited = false;
    try { worker = new std::thread(run); }
    catch (...) {
        stopping = exited = true;
        logging::Warn("Cannot create TrueGear worker");
    }
}

bool Online() {
    std::lock_guard lock(guard);
    return online && !stopping;
}

bool Submit(const char* name, float gain, float angle, float height, bool server) {
    if (!name || !*name) return false;
    std::string key(name);
    for (char& c : key) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    auto pattern = tg::map(key,gain,1.f,angle,height);
    if (pattern.empty()) { logging::Info("drop invalid_pattern"); return false; }
    std::lock_guard lock(guard);
    logging::Info("event %s source=%s gain=%.3f angle=%.1f height=%.2f", key.c_str(),server?"campaign":"client",gain,angle,height);
    if (!online || stopping) { logging::Info("drop %s offline",key.c_str()); return false; }
    const auto now = Clock::now();
    if(!routes::select(key,pattern,gain,angle,height,now))return false;

    if (key == "player_jump" || key == "player_double_jump" || key == "player_land") {
        auto& move = key == "player_jump" ? jump : key == "player_double_jump" ? doubleJump : land;
        // Preserve distinct local jumps (including double jump). Reject a
        // second server notification for the same frame, in either order.
        if (move.at != Clock::time_point{} &&
            ((server != move.fromServer && now - move.at < 140ms) ||
             (server && move.fromServer && now - move.at < 35ms))) {
            logging::Info("drop %s duplicate",key.c_str());
            return false;
        }
        move = {now, server};
    }
    // Separate inputs can describe the same incident (damage and shield
    // change, killed callback and reset, or projectile and blast damage).
    Clock::time_point* last=nullptr;
    auto minimum=95ms;
    if (tg::deathCue(key)) { last=&death; minimum=650ms; }
    if (key=="titan_destroyed") { last=&titanLoss; minimum=650ms; }
    if (key=="player_dodge") { last=&dodge; minimum=140ms; }
    if (key=="timeshift_charge") { last=&windup; minimum=250ms; }
    if (key=="grenade_store") { last=&storeGrenade; minimum=140ms; }
    if (key=="shield_damage") last=&shield;
    if (key=="explosion") last=&blast;
    if (key=="enemy_footstep") { last=&stomp; minimum=125ms; }
    if (last) {
        if (*last!=Clock::time_point{} && now-*last<minimum) {
            logging::Info("drop %s duplicate",key.c_str());
            return false;
        }
        *last=now;
    }
    if (queue.size()>=32) {
        logging::Info("drop %s queue_full",queue.front().key.c_str());
        queue.pop_front();
    }
    queue.push_back({std::move(key),std::move(pattern),Clock::now(),generation});
    wake.notify_one();
    return true;
}

void ClearPending() {
    std::lock_guard lock(guard);
    logging::Info("stop queued=%zu",queue.size());
    ++generation;
    clearEvents();
}

bool ClosePlayer() {
    std::unique_lock lock(guard);
    if (!worker) return true;
    stopping = true;
    clearEvents();
    wake.notify_all();
    // Retain ownership on timeout. A repeated Unload must still veto
    // unloading while WinHTTP or the receiver is inside this DLL.
    if (!wake.wait_for(lock,2s,[]{ return exited; })) return false;
    worker->join();
    delete worker;
    worker = nullptr;
    return true;
}
}
