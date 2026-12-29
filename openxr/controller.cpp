// The explicit OpenXR layer has no Northstar or Player dependency. At
// startup only forward the loader calls. Observe paths as the game creates
// them, never call into the runtime from the loader's instance constructor.
#include "bridge.h"
#include <windows.h>
#include <openxr/openxr_loader_negotiation.h>
#include <algorithm>
#include <atomic>
#include <cstring>
#include <cwchar>

namespace {
constexpr char layerName[] = "XR_APILAYER_TF2VR_truegear";
std::atomic<bool> active{false};

// The Windows OpenXR loader dispatches a single live instance per process.
PFN_xrGetInstanceProcAddr nextGipa = nullptr;
PFN_xrApplyHapticFeedback nextApply = nullptr;
PFN_xrStopHapticFeedback nextStop = nullptr;
PFN_xrDestroyInstance nextDestroy = nullptr;
PFN_xrStringToPath nextPath = nullptr;
std::atomic<XrPath> leftHand{XR_NULL_PATH}, rightHand{XR_NULL_PATH};
SRWLOCK receiverLock = SRWLOCK_INIT;
TGReceiver receiver = nullptr;

void dispatch(unsigned hands, float amplitude, int ms) {
    if (!hands) return;
    AcquireSRWLockShared(&receiverLock);
    if (receiver && active) receiver(hands, amplitude, ms);
    ReleaseSRWLockShared(&receiverLock);
}

XrResult XRAPI_CALL stringToPath(XrInstance instance, const char* text, XrPath* path) {
    const auto result = nextPath(instance,text,path);
    if (result == XR_SUCCESS && text && path) {
        if (!std::strcmp(text,"/user/hand/left")) leftHand = *path;
        if (!std::strcmp(text,"/user/hand/right")) rightHand = *path;
    }
    return result;
}

bool isGame() {
    wchar_t path[MAX_PATH]{}, flag[2]{};
    const auto len = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (!len || len >= MAX_PATH || GetEnvironmentVariableW(L"TF2VR_OPENXR",flag,2)!=1 || flag[0]!=L'1')
        return false;
    if (GetEnvironmentVariableW(L"TRUEGEAR_NO_CONTROLLER_HAPTICS",flag,2)==1 && flag[0]==L'1')
        return false;
    const auto slash = std::wcsrchr(path,L'\\');
    return slash && !_wcsicmp(slash+1,L"Titanfall2VRLauncher.exe");
}

unsigned mask(XrPath path) {
    if (path && path == leftHand) return 1;
    if (path && path == rightHand) return 2;
    return path == XR_NULL_PATH ? 3 : 0;
}

XrResult XRAPI_CALL apply(XrSession session, const XrHapticActionInfo* action,
                          const XrHapticBaseHeader* feedback) {
    const auto result = nextApply(session,action,feedback);
    if (!active || result != XR_SUCCESS || !action || !feedback || feedback->type != XR_TYPE_HAPTIC_VIBRATION)
        return result;
    const auto& v = *reinterpret_cast<const XrHapticVibration*>(feedback);
    const auto hands = mask(action->subactionPath);
    if (v.amplitude == 0) dispatch(hands,0,0);
    else if (v.duration > 0 || v.duration == XR_MIN_HAPTIC_DURATION) {
        int ms = v.duration == XR_MIN_HAPTIC_DURATION ? 55 :
                 int(std::clamp<XrDuration>(v.duration/1000000,1,110));
        dispatch(hands,v.amplitude,ms);
    }
    return result;
}

XrResult XRAPI_CALL stop(XrSession session, const XrHapticActionInfo* action) {
    const auto result = nextStop(session,action);
    if (result==XR_SUCCESS && action) {
        dispatch(mask(action->subactionPath),0,0);
    }
    return result;
}

XrResult XRAPI_CALL destroy(XrInstance instance) {
    auto result = nextDestroy(instance);
    if (result==XR_SUCCESS) {
        dispatch(3,0,0);
        active = false;
    }
    return result;
}

XrResult XRAPI_CALL getProc(XrInstance instance, const char* name, PFN_xrVoidFunction* fn) {
    if (!fn || !name) return XR_ERROR_VALIDATION_FAILURE;
    *fn = nullptr;
    if (!nextGipa) return XR_ERROR_FUNCTION_UNSUPPORTED;
    const auto result = nextGipa(instance,name,fn);
    if (result != XR_SUCCESS || !*fn || !instance || !active) return result;
    if (!std::strcmp(name,"xrStringToPath")) *fn = reinterpret_cast<PFN_xrVoidFunction>(stringToPath);
    else if (!std::strcmp(name,"xrApplyHapticFeedback")) *fn = reinterpret_cast<PFN_xrVoidFunction>(apply);
    else if (!std::strcmp(name,"xrStopHapticFeedback")) *fn = reinterpret_cast<PFN_xrVoidFunction>(stop);
    else if (!std::strcmp(name,"xrDestroyInstance")) *fn = reinterpret_cast<PFN_xrVoidFunction>(destroy);
    else if (!std::strcmp(name,"xrGetInstanceProcAddr")) *fn = reinterpret_cast<PFN_xrVoidFunction>(getProc);
    return result;
}

template<class T> void resolve(XrInstance instance, const char* name, T& out) {
    PFN_xrVoidFunction fn{};
    out = nextGipa(instance,name,&fn)==XR_SUCCESS ? reinterpret_cast<T>(fn) : nullptr;
}

XrResult XRAPI_CALL create(const XrInstanceCreateInfo* info, const XrApiLayerCreateInfo* layer,
                           XrInstance* instance) {
    if (!info || !instance || !layer || !layer->nextInfo ||
        !layer->nextInfo->nextCreateApiLayerInstance || !layer->nextInfo->nextGetInstanceProcAddr)
        return XR_ERROR_INITIALIZATION_FAILED;
    const auto next = layer->nextInfo;
    auto forwarded = *layer;
    forwarded.nextInfo = next->next;
    const auto result = next->nextCreateApiLayerInstance(info,&forwarded,instance);
    if (result!=XR_SUCCESS) return result;
    nextGipa = next->nextGetInstanceProcAddr;
    if (!isGame()) return result;
    resolve(*instance,"xrApplyHapticFeedback",nextApply);
    resolve(*instance,"xrStopHapticFeedback",nextStop);
    resolve(*instance,"xrDestroyInstance",nextDestroy);
    resolve(*instance,"xrStringToPath",nextPath);
    leftHand = rightHand = XR_NULL_PATH;
    active = nextApply && nextStop && nextDestroy && nextPath;
    return result;
}
}

extern "C" __declspec(dllexport) int TF2VR_BindHapticsV1(TGReceiver sink) {
    AcquireSRWLockExclusive(&receiverLock);
    const bool ready = !sink || (active && (!receiver || receiver == sink));
    if (ready) receiver = sink;
    ReleaseSRWLockExclusive(&receiverLock);
    return ready ? 1 : 0;
}

extern "C" __declspec(dllexport) XrResult XRAPI_CALL xrNegotiateLoaderApiLayerInterface(
        const XrNegotiateLoaderInfo* loader, const char* name, XrNegotiateApiLayerRequest* req) {
    if (!loader || !name || !req || std::strcmp(name,layerName) ||
        loader->structType!=XR_LOADER_INTERFACE_STRUCT_LOADER_INFO ||
        loader->structVersion!=XR_LOADER_INFO_STRUCT_VERSION || loader->structSize!=sizeof(*loader) ||
        req->structType!=XR_LOADER_INTERFACE_STRUCT_API_LAYER_REQUEST ||
        req->structVersion!=XR_API_LAYER_INFO_STRUCT_VERSION || req->structSize!=sizeof(*req) ||
        loader->minInterfaceVersion>1 || loader->maxInterfaceVersion<1 ||
        loader->minApiVersion>XR_CURRENT_API_VERSION || loader->maxApiVersion<XR_MAKE_VERSION(1,0,0))
        return XR_ERROR_INITIALIZATION_FAILED;
    req->layerInterfaceVersion = 1;
    req->layerApiVersion = std::min<XrVersion>(loader->maxApiVersion,XR_CURRENT_API_VERSION);
    req->getInstanceProcAddr = getProc;
    req->createApiLayerInstance = create;
    return XR_SUCCESS;
}
