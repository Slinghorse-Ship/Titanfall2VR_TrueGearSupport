#include <openxr/openxr_loader_negotiation.h>
#include <cstring>
static XrResult create(const XrInstanceCreateInfo*,XrInstance* i) { *i=(XrInstance)123;return XR_SUCCESS; }
static XrResult destroy(XrInstance) { return XR_SUCCESS; }
static XrResult path(XrInstance,const char* s,XrPath* p) { *p=strstr(s,"left") ? 1:2; return XR_SUCCESS; }
static XrResult apply(XrSession,const XrHapticActionInfo*,const XrHapticBaseHeader*) {return XR_SUCCESS;}
static XrResult stop(XrSession,const XrHapticActionInfo*) {return XR_SUCCESS;}
static XrResult enumerate(const char*,uint32_t,uint32_t* n,XrExtensionProperties*) { *n=0; return XR_SUCCESS;}
static XrResult gipa(XrInstance,const char* n, PFN_xrVoidFunction* f) {
#define F(name,fn) if(!strcmp(n,#name)){*f=(PFN_xrVoidFunction)fn; return XR_SUCCESS;}
 F(xrGetInstanceProcAddr,gipa)
 F(xrCreateInstance,create)
 F(xrDestroyInstance,destroy)
 F(xrStringToPath,path)
 F(xrApplyHapticFeedback,apply)
 F(xrStopHapticFeedback,stop)
 F(xrEnumerateInstanceExtensionProperties,enumerate)
 *f=nullptr; return XR_ERROR_FUNCTION_UNSUPPORTED;
}
extern "C" XrResult xrNegotiateLoaderRuntimeInterface(const XrNegotiateLoaderInfo*,XrNegotiateRuntimeRequest* r) {
 r->runtimeInterfaceVersion=1;r->runtimeApiVersion=XR_MAKE_VERSION(1,0,0);r->getInstanceProcAddr=gipa;return XR_SUCCESS;
}
