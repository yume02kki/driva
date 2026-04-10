#pragma once

// Minimal MinHook wrapper, modeled directly on
// OpenVR-SpaceCalibrator/OpenVR-SpaceCalibratorDriver/Hooking.h.
//
// The trick is reading a function pointer out of an object's vtable:
//   void **vtable = *(void ***)object;   // dereference vptr
//   targetFunc    = vtable[slot];        // index into the table
// then handing targetFunc to MinHook to install a trampoline.

#include <MinHook.h>
#include <map>
#include <string>

class IHook {
public:
    const std::string name;

    explicit IHook(std::string n) : name(std::move(n)) {}
    virtual ~IHook() = default;

    virtual void Destroy() = 0;

    static bool Exists(const std::string& name);
    static void Register(IHook* hook);
    static void Unregister(IHook* hook);
    static void DestroyAll();

private:
    static std::map<std::string, IHook*> s_hooks;
};

template <class FuncType>
class Hook : public IHook {
public:
    FuncType originalFunc = nullptr;

    explicit Hook(const std::string& name) : IHook(name) {}

    bool CreateHookInObjectVTable(void* object, int vtable_offset, void* detour) {
        // For MSVC-style virtual classes the first member of the object
        // is the vptr. Dereference once to reach the vtable, then index.
        void** vtable = *reinterpret_cast<void***>(object);
        m_targetFunc  = vtable[vtable_offset];

        MH_STATUS err = MH_CreateHook(m_targetFunc, detour, reinterpret_cast<LPVOID*>(&originalFunc));
        if (err != MH_OK) {
            return false;
        }
        err = MH_EnableHook(m_targetFunc);
        if (err != MH_OK) {
            MH_RemoveHook(m_targetFunc);
            return false;
        }
        m_enabled = true;
        return true;
    }

    void Destroy() override {
        if (m_enabled) {
            MH_RemoveHook(m_targetFunc);
            m_enabled = false;
        }
    }

private:
    bool  m_enabled    = false;
    void* m_targetFunc = nullptr;
};
