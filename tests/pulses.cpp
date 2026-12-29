// Deterministic OpenXR timing tests. No runtime, network or headset.
#include "controller_pulse.h"
#include <cassert>
#include <chrono>
#include <iostream>

using namespace std::chrono_literals;
using Pulse = tg::ControllerPulse;

int main(int argc, char**) {
    auto t = Pulse::Time{} + 1s;
    Pulse p;
    // A one-frame vibration is released before the former 30 ms window.
    assert(p.add(t,1,.10f,27));
    assert(p.add(t+1ms,2,.16f,27));
    assert(p.ready==t+5ms);
    auto pulse=p.take(p.ready);
    assert(pulse.motors.size()==8 && pulse.end==75 && pulse.strength==30);
    p.stop(3);
    assert(!p.add(t+14ms,3,1,27) && !p.hands);
    assert(p.add(t+105ms,3,.4f,27));
    p.stop(3);
    assert(!p.hands);
    p={};
    assert(p.add(t,3,1,27));
    p.stop(2);
    assert(p.hands==1 && p.take(p.ready).motors.size()==4);
    // A named effect cancels pending signals and keeps the longer merge
    // window through the following burst, including a stop on the next frame.
    p={};
    assert(p.add(t,1,1,27));
    p.named(t+3ms,200);
    assert(!p.hands && !p.add(t+202ms,1,1,27));
    assert(p.add(t+203ms,1,.1f,27) && p.ready==t+233ms);
    p.stop(1);
    assert(!p.hands);
    assert(p.add(t+300ms,2,.1f,27));
    pulse=p.take(p.ready);
    assert(pulse.strength==14 && pulse.end==55);
    assert(!p.add(t+509ms,2,.1f,27));
    assert(p.add(t+510ms,2,.1f,27) && p.ready==t+515ms);
    p={};
    int count=0;
    for (int i=0;i<1000;++i) {
        auto now=t+Pulse::Ms(i);
        if (p.hands && p.ready<=now) {
            ++count;
            pulse=p.take(now);
            assert(pulse.strength==75 && pulse.end==110);
        }
        p.add(now,3,1,500);
    }
    assert(count==9);
    if (argc==1) {
        std::cout << "OpenXR Vibrations short stops, merge, priority, bounds and recovery OK\n";
        return 0;
    }
    // Local timing replay. Read only millisecond offsets, hand masks,
    // amplitudes and durations. Never send data to a live Player.
    p={};
    auto flush=[&](Pulse::Time now) {
        if (p.hands && p.ready<=now) {
            auto when=(p.ready-t)/1ms;
            auto stage=p.take(p.ready);
            std::cout << when << " " << stage.strength << " " << stage.end << "\n";
        }
    };
    int offset,mask,ms;
    float level;
    while (std::cin>>offset>>mask>>level>>ms) {
        auto now=t+Pulse::Ms(offset);
        flush(now);
        if (ms==0) p.stop(mask);
        else p.add(now,mask,level,ms);
    }
    flush(p.ready);
}
