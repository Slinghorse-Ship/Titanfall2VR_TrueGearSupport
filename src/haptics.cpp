#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include "haptics.h"
#include "log.h"
#include "effects.h"
#include "player.h"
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
Movement jump, land;
Clock::time_point death{}, shield{}, blast{}, stomp{};
Clock::time_point titanLoss{}, dodge{}, windup{}, storeGrenade{};

// OpenXR can emit a stream of short updates per hand. Collect a pair for
// one frame and prefer any nearby named game pulse. Protected by guard.
struct ControllerPulse {
    unsigned hands = 0;
    int strength[2]{}, ms[2]{};
    Clock::time_point at{};
};
ControllerPulse pending;
Clock::time_point quietUntil{};
unsigned controllerCount = 0;

void clearEvents() {
    queue.clear();
    pending = {};
    quietUntil = {};
    jump = land = {};
    death = shield = blast = stomp = {};
    titanLoss = dodge = windup = storeGrenade = {};
}

void flushController() {
    if (!pending.hands) return;
    auto now = Clock::now();
    if (now - pending.at < 30ms) return;
    if (now - pending.at > 100ms) logging::Info("drop controller stale");
    else {
        const auto hands = pending.hands;
        tg::Track pulse{0, std::max(pending.ms[0],pending.ms[1]),
                        std::max(pending.strength[0],pending.strength[1]), {}};
        if (hands & 1) pulse.motors = {8,12,108,112};
        if (hands & 2) pulse.motors.insert(pulse.motors.end(), {11,15,111,115});
        queue.push_back({hands == 1 ? "controller_l" : hands == 2 ? "controller_r" : "controller_both",
                         {std::move(pulse)}, pending.at, generation});
        quietUntil = now + 180ms;
    }
    pending = {};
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
                    warned = false;
                    std::unique_lock lock(guard);
                    online = true;
                    bool sawController = false;
                    controllerCount = 0;
                    while (!stopping && player.connected()) {
                        auto deadline = Clock::now() + 25ms;
                        if (pending.hands) deadline = std::min(deadline, pending.at + 30ms);
                        if (queue.empty()) wake.wait_until(lock, deadline);
                        if (stopping || !player.connected()) break;
                        if (!sawController && controllerCount) {
                            sawController = true;
                            lock.unlock();
                            logging::Info("OpenXR controller vibration received");
                            lock.lock();
                            if (stopping || !player.connected()) break;
                        }
                        flushController();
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
                    logging::Info("disconnect queued=%zu pending=%u",queue.size(),pending.hands);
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
    if (key == "player_jump" || key == "player_land") {
        auto& move = key == "player_jump" ? jump : land;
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
    if (pending.hands) logging::Info("drop controller named_event");
    pending = {};
    // A generic controller pulse must not mask the tail of a named cue.
    // Named events such as shooting during a slide remain independent.
    const auto quiet = std::max(95ms, std::chrono::milliseconds(pattern.back().end));
    quietUntil = std::max(quietUntil, now + quiet);
    if (queue.size()>=32) {
        logging::Info("drop %s queue_full",queue.front().key.c_str());
        queue.pop_front();
    }
    queue.push_back({std::move(key),std::move(pattern),Clock::now(),generation});
    wake.notify_one();
    return true;
}

void Controller(unsigned hands, float amplitude, int ms) {
    if (!hands || hands > 3 || !std::isfinite(amplitude) || amplitude <= 0 || amplitude > 1 || ms <= 0)
        return;
    std::lock_guard lock(guard);
    logging::Info("xr hands=%u amplitude=%.3f ms=%d",hands,amplitude,ms);
    if (!online || stopping) { logging::Info("drop controller offline"); return; }
    ++controllerCount;
    const auto now = Clock::now();
    if (now < quietUntil) { logging::Info("drop controller cooldown_or_game"); return; }
    if (pending.hands) logging::Info("xr_merge previous=%u",pending.hands);
    if (!pending.hands) pending.at = now;
    pending.hands |= hands;
    for (unsigned i=0; i<2; ++i) {
        if (!(hands & (1u<<i))) continue;
        pending.strength[i] = std::max({pending.strength[i], tg::kMinimumStrength, int(std::round(tg::kControllerMax*amplitude))});
        pending.ms[i] = std::max(pending.ms[i], std::clamp(ms, 55, 110));
    }
    wake.notify_one();
}

void StopController(unsigned hands) {
    logging::Info("xr_stop hands=%u", hands);
    std::lock_guard lock(guard);
    for (unsigned i=0; i<2; ++i)
        if (hands & (1u<<i)) pending.strength[i] = pending.ms[i] = 0;
    pending.hands &= ~hands;
    if (!pending.hands) pending = {};
}

void ClearPending() {
    std::lock_guard lock(guard);
    logging::Info("stop queued=%zu pending=%u",queue.size(),pending.hands);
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
