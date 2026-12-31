// Fixed memory, bounded disk use, no file access in an XR or script callback.
#include "log.h"
#include <array>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <cstdio>
#include <cstdarg>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <thread>

namespace logging {
namespace {
using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;
namespace fs = std::filesystem;
constexpr size_t limit = 8*1024*1024;
struct Line { long long ms; char message[448]; };
std::array<Line,1024> lines;
std::mutex guard;
std::condition_variable cv;
std::thread* writer = nullptr;
Clock::time_point epoch;
bool accepting=false, done=true, verbose=true;
unsigned first=0, count=0, lost=0;
void writeLog(fs::path folder) noexcept {
    try {
        fs::create_directories(folder);
        const auto path = folder / "session.log";
        const auto older = folder / "previous.log";
        std::ofstream out;
        auto rotate = [&] {
            if (out.is_open()) out.close();
            if (fs::exists(path)) {
                if (fs::exists(older)) fs::remove(older);
                fs::rename(path, older);
            }
            out.open(path,std::ios::trunc|std::ios::binary);
            if (!out) throw std::runtime_error("diagnostics unavailable");
            out << "0 TrueGear 0.2.10 ms_since_start shake_only\n";
        };
        rotate();
        auto flush = Clock::now()+250ms;
        for (;;) {
            std::unique_lock lock(guard);
            cv.wait_until(lock, flush, [] {return count || !accepting;});
            if (!count && !accepting) break;
            Line item{};
            bool present=count!=0;
            if (present) {
                item=lines[first];
                first=(first+1)%lines.size();
                --count;
            }
            unsigned missed=lost;
            lost=0;
            lock.unlock();
            if (out.tellp() >= std::streamoff(limit)) rotate();
            if (missed) out << item.ms << " trace_overflow count=" << missed << '\n';
            if (present) out << item.ms << ' ' << item.message << '\n';
            if (Clock::now() >= flush) {
                out.flush();
                flush=Clock::now()+250ms;
            }
            if (!out) break;
        }
    } catch (...) {} // An unwritable log must never stop the Player.
    std::lock_guard lock(guard);
    accepting=false;
    done=true;
    cv.notify_all();
}
void record(bool warning, const char* fmt, va_list args) {
    std::lock_guard lock(guard);
    if (!accepting || (!verbose && !warning)) return;
    if (count>=lines.size()) { ++lost; return; }
    auto& line=lines[(first+count++)%lines.size()];
    line.ms=std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-epoch).count();
    std::vsnprintf(line.message,sizeof line.message,fmt,args);
    cv.notify_one();
}
}
void Info(const char* fmt, ...) {
    va_list args;
    va_start(args,fmt);
    record(false,fmt,args);
    va_end(args);
}
void Warn(const char* fmt, ...) {
    va_list args;
    va_start(args,fmt);
    record(true,fmt,args);
    va_end(args);
}
bool Open() {
    std::lock_guard lock(guard);
    if (writer) return accepting;
    try {
#ifdef _WIN32
        auto home=_wgetenv(L"LOCALAPPDATA");
#else
        auto home=std::getenv("LOCALAPPDATA");
#endif
        if (!home || !*home) return false;
        auto option=std::getenv("TRUEGEAR_TRACE");
        verbose=!option || option[0]!='0';
        epoch=Clock::now();
        first=count=lost=0;
        accepting=true;
        done=false;
        writer=new std::thread(writeLog,fs::path(home)/"TF2VR-TrueGear"/"Logs");
        return true;
    } catch (...) { accepting=false; done=true; return false; }
}
bool Close() {
    std::unique_lock lock(guard);
    if (!writer) return true;
    accepting=false;
    cv.notify_all();
    if (!cv.wait_for(lock, 2s, [] {return done;})) return false;
    writer->join();
    delete writer;
    writer=nullptr;
    return true;
}
}
