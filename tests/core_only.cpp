// Built with just the two Player headers and fake platform headers in an
// empty directory. WinHttpWebSocketSend writes one line to stdout.
#include "effects.h"
#include "player.h"
#include <cassert>
#ifndef TF2VR_MOCK_TRANSPORT
#error "Only use the offline transport for this test"
#endif

int main(int argc, char** argv) {
    available = true;
    tg::Player player;
    assert(player.connect());
    for (int row=0; row<5; ++row) {
        for (int sector=0; sector<8; ++sector) {
            for (int i=1; i<argc; ++i) {
                auto p = tg::map(argv[i],1,1,45.f*sector,(2-row)*.25f);
                std::string message = tg::message(p,argv[i]);
                assert(!message.empty() && player.send(message));
            }
        }
    }
    assert(sends==40*(argc-1));
}
