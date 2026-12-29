// Use the system OpenXR loader with the adjacent fake runtime, no headset.
// Fail if the layer depends on the Northstar plugin being preloaded.
#include "../../openxr/bridge.h"
#include <openxr/openxr.h>
#include <cassert>
#include <cstring>
#include <dlfcn.h>

static int pulses = 0;
static void receive(unsigned hands, float power, int ms) noexcept {
    if (!ms) return;
    assert(hands == 1 && power == .7f && ms == 110);
    ++pulses;
}

int main(int argc, char** argv) {
    assert(argc==2);
    for (int pass=0; pass<3; ++pass) {
        XrInstanceCreateInfo info{};
        info.type=XR_TYPE_INSTANCE_CREATE_INFO;
        std::strcpy(info.applicationInfo.applicationName,"Test");
        info.applicationInfo.apiVersion=XR_MAKE_VERSION(1,0,0);
        XrInstance instance{};
        assert(xrCreateInstance(&info,&instance)==XR_SUCCESS);
        // Startup can abort before the Player plugin has initialized.
        if (pass==0) {
            assert(xrDestroyInstance(instance)==XR_SUCCESS);
            continue;
        }
        XrHapticActionInfo action{};
        action.type=XR_TYPE_HAPTIC_ACTION_INFO;
        assert(xrStringToPath(instance,"/user/hand/left",&action.subactionPath)==XR_SUCCESS);
        XrHapticVibration vib{};
        vib.type=XR_TYPE_HAPTIC_VIBRATION;
        vib.amplitude=.7f;
        vib.duration=110000000;
        auto emit=[&] {
            auto session=reinterpret_cast<XrSession>(456);
            assert(xrApplyHapticFeedback(session,&action,reinterpret_cast<XrHapticBaseHeader*>(&vib))==XR_SUCCESS);
        };
        emit();
        assert(pulses==pass-1);
        auto layer=dlopen(argv[1],RTLD_NOW|RTLD_NOLOAD);
        assert(layer && !dlsym(layer,"CreateInterface"));
        auto bind=reinterpret_cast<TGBind>(dlsym(layer,TGEntry));
        assert(bind && bind(receive));
        emit();
        assert(pulses==pass);
        if (pass==1) {
            // Northstar unloads first. OpenXR must continue forwarding to the runtime.
            assert(bind(nullptr));
            emit();
            assert(pulses==pass);
            assert(dlclose(layer)==0);
            assert(xrDestroyInstance(instance)==XR_SUCCESS);
        } else {
            // The runtime goes away first. The plugin still holds a reference.
            assert(xrDestroyInstance(instance)==XR_SUCCESS);
            assert(bind(nullptr) && !bind(receive));
            assert(dlclose(layer)==0);
        }
    }
}
