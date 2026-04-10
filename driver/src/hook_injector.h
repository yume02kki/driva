#pragma once

#include <openvr_driver.h>

class ServerProvider;

// Install MinHook trampolines on:
//   - IVRDriverContext::GetGenericInterface (vtable slot 0)
//   - IVRServerDriverHost::TrackedDevicePoseUpdated (vtable slot 1)
//
// Once installed, every TrackedDevicePoseUpdated call from any driver
// loaded into vrserver routes through ServerProvider::HandleDevicePoseUpdated.
void InjectHooks(ServerProvider* provider, vr::IVRDriverContext* ctx);
void DisableHooks();
