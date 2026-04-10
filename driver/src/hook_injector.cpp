#include "hook_injector.h"

#include <cstring>
#include <string>

#include "hooking.h"
#include "server_provider.h"

// The single ServerProvider instance the detours forward to.
static ServerProvider* g_provider = nullptr;

// vrserver may hand out either of these IVRServerDriverHost interface
// versions depending on which driver in the process asked for it. We
// hook them independently — both end up calling HandleDevicePoseUpdated.
static Hook<void (*)(vr::IVRServerDriverHost*, uint32_t, const vr::DriverPose_t&, uint32_t)>
    g_poseHook005("IVRServerDriverHost005::TrackedDevicePoseUpdated");

static Hook<void (*)(vr::IVRServerDriverHost*, uint32_t, const vr::DriverPose_t&, uint32_t)>
    g_poseHook006("IVRServerDriverHost006::TrackedDevicePoseUpdated");

static Hook<void* (*)(vr::IVRDriverContext*, const char*, vr::EVRInitError*)>
    g_getInterfaceHook("IVRDriverContext::GetGenericInterface");

static void DetourPose005(vr::IVRServerDriverHost* self,
                          uint32_t                 device_id,
                          const vr::DriverPose_t&  new_pose,
                          uint32_t                 pose_struct_size) {
    vr::DriverPose_t pose = new_pose;
    if (g_provider && g_provider->HandleDevicePoseUpdated(device_id, pose)) {
        g_poseHook005.originalFunc(self, device_id, pose, pose_struct_size);
    }
}

static void DetourPose006(vr::IVRServerDriverHost* self,
                          uint32_t                 device_id,
                          const vr::DriverPose_t&  new_pose,
                          uint32_t                 pose_struct_size) {
    vr::DriverPose_t pose = new_pose;
    if (g_provider && g_provider->HandleDevicePoseUpdated(device_id, pose)) {
        g_poseHook006.originalFunc(self, device_id, pose, pose_struct_size);
    }
}

static void* DetourGetGenericInterface(vr::IVRDriverContext* self,
                                       const char*           iface_version,
                                       vr::EVRInitError*     out_err) {
    void* iface = g_getInterfaceHook.originalFunc(self, iface_version, out_err);
    if (!iface || !iface_version) {
        return iface;
    }

    // Hook the host's TrackedDevicePoseUpdated (vtable slot 1) the first
    // time vrserver hands out the interface to anyone in the process.
    // Vtables are per-class, so once installed it captures every driver.
    if (std::strcmp(iface_version, "IVRServerDriverHost_005") == 0) {
        if (!IHook::Exists(g_poseHook005.name)) {
            if (g_poseHook005.CreateHookInObjectVTable(iface, 1, reinterpret_cast<void*>(&DetourPose005))) {
                IHook::Register(&g_poseHook005);
            }
        }
    } else if (std::strcmp(iface_version, "IVRServerDriverHost_006") == 0) {
        if (!IHook::Exists(g_poseHook006.name)) {
            if (g_poseHook006.CreateHookInObjectVTable(iface, 1, reinterpret_cast<void*>(&DetourPose006))) {
                IHook::Register(&g_poseHook006);
            }
        }
    }

    return iface;
}

void InjectHooks(ServerProvider* provider, vr::IVRDriverContext* ctx) {
    g_provider = provider;

    if (MH_Initialize() != MH_OK) {
        return;
    }

    // Slot 0 of IVRDriverContext is GetGenericInterface. Hooking it lets
    // us see every interface request from every driver in the process,
    // including the ones loaded after us.
    if (g_getInterfaceHook.CreateHookInObjectVTable(ctx, 0, reinterpret_cast<void*>(&DetourGetGenericInterface))) {
        IHook::Register(&g_getInterfaceHook);
    }
}

void DisableHooks() {
    IHook::DestroyAll();
    MH_Uninitialize();
    g_provider = nullptr;
}
