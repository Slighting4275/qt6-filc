#include "dawn/dawn_thread_dispatch_proc.h"

#include <cassert>
#include <string_view>
#include <thread>

struct WGPUDeviceImpl { std::uint32_t id; };
struct WGPUInstanceImpl { unsigned references; };

int main()
{
    WGPUInstanceDescriptor descriptor {42};
    WGPUDeviceImpl device {7};
    static WGPUInstanceImpl instance {1};
    DawnProcTable defaults {};
    defaults.createInstance = [](const WGPUInstanceDescriptor *value) {
        return value->version == 42 ? &instance : nullptr;
    };
    defaults.getProcAddress = [](WGPUStringView name) -> WGPUProc {
        if (std::string_view(name.data) == "target")
            return +[] {};
        return nullptr;
    };
    defaults.deviceGetId = [](WGPUDevice value) { return value->id; };
    defaults.instanceAddRef = [](WGPUInstance value) { ++value->references; };
    defaults.instanceRelease = [](WGPUInstance value) { --value->references; };
    defaults.adapterInfoFreeMembers = [](WGPUAdapterInfo info) {
        assert(std::string_view(info.description.data) == "adapter");
    };

    dawnProcSetProcs(&defaults);
    assert(wgpuCreateInstance(&descriptor) == &instance);
    assert(wgpuGetProcAddress({"target"}));
    wgpuInstanceAddRef(&instance);
    assert(instance.references == 2);
    wgpuInstanceRelease(&instance);
    assert(instance.references == 1);
    wgpuAdapterInfoFreeMembers({{"adapter"}});

    dawnProcSetDefaultThreadProcs(&defaults);
    dawnProcSetProcs(&dawnThreadDispatchProcTable);
    DawnProcTable override {};
    override.deviceGetId = [](WGPUDevice value) { return value->id + 10; };
    dawnProcSetPerThreadProcs(&override);
    assert(wgpuDeviceGetId(&device) == 17);
    assert(wgpuCreateInstance(&descriptor) == &instance);
    std::thread other([&] {
        assert(wgpuDeviceGetId(&device) == 7);
        dawnProcSetPerThreadProcs(&override);
        assert(wgpuDeviceGetId(&device) == 17);
        dawnProcSetPerThreadProcs(nullptr);
        assert(wgpuDeviceGetId(&device) == 7);
    });
    other.join();
    assert(wgpuDeviceGetId(&device) == 17);
    dawnProcSetPerThreadProcs(nullptr);
    assert(wgpuDeviceGetId(&device) == 7);
    dawnProcSetDefaultThreadProcs(nullptr);
    dawnProcSetProcs(nullptr);
    assert(!wgpuCreateInstance(&descriptor));
}
