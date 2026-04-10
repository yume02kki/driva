#include "hooking.h"

std::map<std::string, IHook*> IHook::s_hooks;

bool IHook::Exists(const std::string& name) {
    return s_hooks.find(name) != s_hooks.end();
}

void IHook::Register(IHook* hook) {
    s_hooks[hook->name] = hook;
}

void IHook::Unregister(IHook* hook) {
    s_hooks.erase(hook->name);
}

void IHook::DestroyAll() {
    for (auto& kv : s_hooks) {
        kv.second->Destroy();
    }
    s_hooks.clear();
}
