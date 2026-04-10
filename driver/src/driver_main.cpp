#include <openvr_driver.h>

#include <cstring>

#include "server_provider.h"

#if defined(_WIN32)
#  define HMD_DLL_EXPORT extern "C" __declspec(dllexport)
#else
#  define HMD_DLL_EXPORT extern "C" __attribute__((visibility("default")))
#endif

static ServerProvider g_serverProvider;

HMD_DLL_EXPORT void* HmdDriverFactory(const char* interface_name, int* return_code) {
    if (std::strcmp(vr::IServerTrackedDeviceProvider_Version, interface_name) == 0) {
        return &g_serverProvider;
    }

    if (return_code) {
        *return_code = vr::VRInitError_Init_InterfaceNotFound;
    }
    return nullptr;
}
