#pragma once

#include <openvr_driver.h>

#include <array>
#include <atomic>

#include "shared_state.h"

// The driver doesn't register any tracked devices of its own. Init only
// installs vtable hooks; HandleDevicePoseUpdated is then called by the
// detour for every pose any driver in vrserver pushes, and we mutate
// the pose in place to add the +5 X offset for real Vive trackers.
class ServerProvider : public vr::IServerTrackedDeviceProvider {
public:
    // IServerTrackedDeviceProvider
    vr::EVRInitError   Init(vr::IVRDriverContext* ctx) override;
    void               Cleanup() override;
    const char* const* GetInterfaceVersions() override { return vr::k_InterfaceVersions; }
    void               RunFrame() override {}
    bool               ShouldBlockStandbyMode() override { return false; }
    void               EnterStandby() override {}
    void               LeaveStandby() override {}

    // Called from the TrackedDevicePoseUpdated detour. Mutates `pose`
    // in-place. Return true to forward the (possibly modified) pose to
    // vrserver, false to suppress it entirely.
    bool HandleDevicePoseUpdated(uint32_t device_id, vr::DriverPose_t& pose);

private:
    void OpenSharedMemory();
    void CloseSharedMemory();

    bool IsViveTracker(uint32_t device_id);

    SharedState* m_shared{nullptr};

#if defined(_WIN32)
    void* m_mappingHandle{nullptr};
#endif

    // -1 = unknown, 0 = not a tracker, 1 = generic tracker
    std::array<int8_t, vr::k_unMaxTrackedDeviceCount> m_classCache;
};
