#include "server_provider.h"

#include <cstring>

#include "hook_injector.h"

#if defined(_WIN32)
#  include <windows.h>
#endif

vr::EVRInitError ServerProvider::Init(vr::IVRDriverContext* ctx) {
    VR_INIT_SERVER_DRIVER_CONTEXT(ctx);

    m_classCache.fill(-1);

    OpenSharedMemory();
    if (m_shared && m_shared->magic != kSharedMagic) {
        std::memset(m_shared, 0, sizeof(*m_shared));
        m_shared->magic   = kSharedMagic;
        m_shared->version = 1;
    }

    InjectHooks(this, ctx);
    return vr::VRInitError_None;
}

void ServerProvider::Cleanup() {
    DisableHooks();
    CloseSharedMemory();
    VR_CLEANUP_SERVER_DRIVER_CONTEXT();
}

bool ServerProvider::IsViveTracker(uint32_t device_id) {
    if (device_id >= m_classCache.size()) {
        return false;
    }
    int8_t cached = m_classCache[device_id];
    if (cached != -1) {
        return cached == 1;
    }

    // First time we see this device. Look up its class via the property
    // container that vrserver has built for it. By the time pose updates
    // start flowing the device has already been Activated, so the
    // properties are populated.
    auto props_iface = vr::VRProperties();
    if (!props_iface) {
        return false;
    }
    auto container = props_iface->TrackedDeviceToPropertyContainer(device_id);
    if (container == vr::k_ulInvalidPropertyContainer) {
        return false;
    }

    vr::ETrackedPropertyError err{};
    int32_t cls = props_iface->GetInt32Property(container, vr::Prop_DeviceClass_Int32, &err);
    if (err != vr::TrackedProp_Success) {
        // Don't poison the cache — try again on the next pose update.
        return false;
    }

    bool is_tracker = (cls == vr::TrackedDeviceClass_GenericTracker);
    m_classCache[device_id] = is_tracker ? 1 : 0;
    return is_tracker;
}

bool ServerProvider::HandleDevicePoseUpdated(uint32_t device_id, vr::DriverPose_t& pose) {
    // Always forward; we only mutate when conditions are met.
    if (!m_shared || m_shared->enabled == 0) {
        return true;
    }
    if (!pose.poseIsValid || !pose.deviceIsConnected) {
        return true;
    }
    if (!IsViveTracker(device_id)) {
        return true;
    }

    // Driver poses are reported in driver-local space and vrserver applies
    // qWorldFromDriverRotation / vecWorldFromDriverTranslation to land them
    // in world space. Adding our shift to vecWorldFromDriverTranslation[0]
    // is the cleanest place — it offsets the device in world X without
    // disturbing rotations, velocities, or driver-local coordinates.
    pose.vecWorldFromDriverTranslation[0] += static_cast<double>(kXOffset);
    return true;
}

#if defined(_WIN32)

void ServerProvider::OpenSharedMemory() {
    m_mappingHandle = CreateFileMappingA(
        INVALID_HANDLE_VALUE,
        nullptr,
        PAGE_READWRITE,
        0,
        sizeof(SharedState),
        kSharedName
    );
    if (!m_mappingHandle) {
        return;
    }
    m_shared = static_cast<SharedState*>(MapViewOfFile(
        m_mappingHandle, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(SharedState)
    ));
}

void ServerProvider::CloseSharedMemory() {
    if (m_shared) {
        UnmapViewOfFile(m_shared);
        m_shared = nullptr;
    }
    if (m_mappingHandle) {
        CloseHandle(m_mappingHandle);
        m_mappingHandle = nullptr;
    }
}

#else

// Stubs — MinHook (and therefore the hook driver) is Windows-only.
void ServerProvider::OpenSharedMemory()  {}
void ServerProvider::CloseSharedMemory() {}

#endif
