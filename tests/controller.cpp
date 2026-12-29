// Real OpenXR types, fake loader/runtime + WinHTTP. Never open a socket.
#include "haptics.h"
#include "../openxr/bridge.h"
#include "player.h"
#include <openxr/openxr_loader_negotiation.h>
#include <cassert>
#include <cstring>
#include <limits>
using namespace std::chrono_literals;
namespace logging {
void Warn(const char*,...) {}
void Info(const char*,...) {}
}
extern "C" XrResult XRAPI_CALL xrNegotiateLoaderApiLayerInterface(
    const XrNegotiateLoaderInfo*, const char*, XrNegotiateApiLayerRequest*);

extern "C" int TF2VR_BindHapticsV1(TGReceiver);
static int calls, stops, pathCalls;
static XrResult outcome = XR_SUCCESS;
static const auto instance = reinterpret_cast<XrInstance>(123);
static const auto session = reinterpret_cast<XrSession>(456);
static XrHapticActionInfo action{};
static XrHapticVibration pulse{};
static auto xrFeedback = reinterpret_cast<const XrHapticBaseHeader*>(&pulse);
static XrResult XRAPI_CALL runtimeApply(XrSession s, const XrHapticActionInfo* a, const XrHapticBaseHeader* v) {
    assert(s==session && a==&action && v==xrFeedback);
    ++calls;
    return outcome;
}
static XrResult XRAPI_CALL runtimeStop(XrSession s, const XrHapticActionInfo* a) {
    assert(s==session && a==&action);
    ++stops;
    return outcome;
}
static XrResult XRAPI_CALL runtimePath(XrInstance i, const char* name, XrPath* path) {
    assert(i==instance);
    ++pathCalls;
    *path = !strcmp(name,"/user/hand/left") ? 1 : 2;
    return XR_SUCCESS;
}
static XrResult XRAPI_CALL runtimeDestroy(XrInstance i) {
    assert(i==instance);
    return XR_SUCCESS;
}
static XrResult XRAPI_CALL gipa(XrInstance i, const char* name, PFN_xrVoidFunction* out) {
    assert(i==instance);
    if (!strcmp(name,"xrApplyHapticFeedback")) *out = reinterpret_cast<PFN_xrVoidFunction>(runtimeApply);
    else if (!strcmp(name,"xrStopHapticFeedback")) *out = reinterpret_cast<PFN_xrVoidFunction>(runtimeStop);
    else if (!strcmp(name,"xrStringToPath")) *out = reinterpret_cast<PFN_xrVoidFunction>(runtimePath);
    else if (!strcmp(name,"xrDestroyInstance")) *out = reinterpret_cast<PFN_xrVoidFunction>(runtimeDestroy);
    else return XR_ERROR_FUNCTION_UNSUPPORTED;
    return XR_SUCCESS;
}
static XrResult XRAPI_CALL create(const XrInstanceCreateInfo*, const XrApiLayerCreateInfo* layer, XrInstance* i) {
    assert(!layer->nextInfo);
    *i = instance;
    return XR_SUCCESS;
}
template<class F> void waitFor(F ready) {
    for (int i=0; i<2000 && !ready(); ++i) std::this_thread::sleep_for(1ms);
    assert(ready());
}
int main() {
    using namespace feedback;
    XrNegotiateLoaderInfo loader{XR_LOADER_INTERFACE_STRUCT_LOADER_INFO,1,sizeof(loader),
                                 1,1,XR_MAKE_VERSION(1,0,0),XR_CURRENT_API_VERSION};
    XrNegotiateApiLayerRequest request{};
    request.structSize=sizeof(request);
    request.structType=XR_LOADER_INTERFACE_STRUCT_API_LAYER_REQUEST;
    request.structVersion=1;
    assert(xrNegotiateLoaderApiLayerInterface(&loader,"bad",&request)==XR_ERROR_INITIALIZATION_FAILED);
    assert(xrNegotiateLoaderApiLayerInterface(&loader,"XR_APILAYER_TF2VR_truegear",&request)==XR_SUCCESS);
    XrApiLayerNextInfo next{};
    next.nextCreateApiLayerInstance=create;
    next.nextGetInstanceProcAddr=gipa;
    XrApiLayerCreateInfo layer{};
    layer.nextInfo=&next;
    XrInstanceCreateInfo info{};
    XrInstance inst{};
    PFN_xrVoidFunction fn{};
    assert(!BindControllerLayer());
    mockLoaded=true;
    assert(!BindControllerLayer() && mockReferences==0);
    mockBind=reinterpret_cast<MockProc>(TF2VR_BindHapticsV1);
    mockGame=false;
    assert(request.createApiLayerInstance(&info,&layer,&inst)==XR_SUCCESS && inst==instance);
    assert(!BindControllerLayer() && !mockReferences);
    auto get=[&](const char* name) {
        assert(request.getInstanceProcAddr(inst,name,&fn)==XR_SUCCESS && fn);
        return fn;
    };
    assert(get("xrApplyHapticFeedback")==reinterpret_cast<PFN_xrVoidFunction>(runtimeApply));
    mockGame=true;
    mockControllerOff=true;
    assert(request.createApiLayerInstance(&info,&layer,&inst)==XR_SUCCESS && !BindControllerLayer() && !mockReferences);
    assert(get("xrApplyHapticFeedback")==reinterpret_cast<PFN_xrVoidFunction>(runtimeApply));
    assert(get("xrStopHapticFeedback")==reinterpret_cast<PFN_xrVoidFunction>(runtimeStop));
    mockControllerOff=false;
    assert(request.createApiLayerInstance(&info,&layer,&inst)==XR_SUCCESS);
    // The layer must never initiate runtime path calls during setup.
    assert(pathCalls==0);
    auto path=reinterpret_cast<PFN_xrStringToPath>(get("xrStringToPath"));
    XrPath left{},right{};
    assert(path(inst,"/user/hand/left",&left)==XR_SUCCESS && left==1);
    assert(path(inst,"/user/hand/right",&right)==XR_SUCCESS && right==2);
    assert(pathCalls==2);
    auto apply=reinterpret_cast<PFN_xrApplyHapticFeedback>(get("xrApplyHapticFeedback"));
    auto stop=reinterpret_cast<PFN_xrStopHapticFeedback>(get("xrStopHapticFeedback"));
    auto destroy=reinterpret_cast<PFN_xrDestroyInstance>(get("xrDestroyInstance"));
    available=true;
    StartPlayer();
    waitFor(Online);
    action.type=XR_TYPE_HAPTIC_ACTION_INFO;
    pulse.type=XR_TYPE_HAPTIC_VIBRATION;
    pulse.duration=XR_MIN_HAPTIC_DURATION;
    auto emit=[&](unsigned hand,float amplitude) {
        action.subactionPath=hand;
        pulse.amplitude=amplitude;
        int n=calls;
        assert(apply(session,&action,xrFeedback)==outcome && calls==n+1);
    };
    emit(1,.7f); // VR startup before the plugin finalizes
    std::this_thread::sleep_for(65ms);
    assert(!sends && !mockReferences);
    assert(BindControllerLayer() && BindControllerLayer() && mockReferences==1);
    outcome=XR_SESSION_NOT_FOCUSED;
    emit(1,1);
    outcome=XR_ERROR_RUNTIME_FAILURE;
    emit(1,1);
    outcome=XR_SUCCESS;
    emit(1,0); emit(1,std::numeric_limits<float>::quiet_NaN()); emit(1,1.1f); emit(5,1);
    std::this_thread::sleep_for(65ms);
    assert(sends==0);
    emit(1,.5f);
    assert(stop(session,&action)==XR_SUCCESS && stops==1);
    std::this_thread::sleep_for(65ms);
    assert(sends==0);
    // A disabled vest still passes through to the runtime. No muted pulse
    // should survive re-enabling, and the next new pulse must be delivered.
    SetControllerEnabled(false);
    emit(1,1); emit(2,1);
    std::this_thread::sleep_for(60ms);
    assert(sends==0);
    SetControllerEnabled(true);
    std::this_thread::sleep_for(60ms);
    assert(sends==0);
    emit(1,.1f); emit(2,1.0f);
    assert(stop(session,&action)==XR_SUCCESS && stops==2);
    waitFor([]{return sends==1;});
    for(int i=0;i<80;i++) emit(2,1);
    std::this_thread::sleep_for(210ms);
    assert(sends==1);
    pulse.duration=500000000;
    emit(2,1.f);
    waitFor([]{return sends==2;});
    std::this_thread::sleep_for(210ms);
    emit(1,.7f); emit(2,.9f);
    waitFor([]{return sends==3;});
    std::this_thread::sleep_for(210ms);
    emit(0,1);
    assert(Submit("player_jump",1,0,0,true));
    assert(!Submit("player_jump"));
    emit(0,1);
    waitFor([]{return sends==4;});
    std::this_thread::sleep_for(160ms);
    assert(sends==4);
    assert(Submit("player_jump"));
    assert(!Submit("player_jump",1,0,0,true));
    waitFor([]{return sends==5;});
    std::this_thread::sleep_for(130ms);
    // Both sides of a named hit must suppress generic controller repeats.
    emit(1,.7f);
    assert(Submit("body_hit",1,180,0));
    emit(2,.7f);
    waitFor([]{return sends==6;});
    std::this_thread::sleep_for(130ms);
    assert(sends==6);
    emit(0,.7f);
    assert(Submit("player_slide"));
    waitFor([]{return sends==7;});
    std::this_thread::sleep_for(125ms);
    emit(0,.7f); // Generic rumble during the last phase must stay quiet.
    std::this_thread::sleep_for(110ms);
    assert(sends==7);
    emit(0,.7f);
    waitFor([]{return sends==8;});
    std::this_thread::sleep_for(210ms);
    emit(0,.5f);
    ClearPending();
    std::this_thread::sleep_for(70ms);
    assert(sends==8);
    emit(0,.8f);
    UnbindControllerLayer();
    emit(1,1);
    assert(!mockReferences);
    std::this_thread::sleep_for(70ms);
    assert(sends==8);
    assert(BindControllerLayer());
    emit(0,1);
    assert(destroy(inst)==XR_SUCCESS);
    UnbindControllerLayer();
    UnbindControllerLayer();
    assert(!BindControllerLayer() && !mockReferences);
    std::this_thread::sleep_for(70ms);
    assert(sends==8 && ClosePlayer());
}
