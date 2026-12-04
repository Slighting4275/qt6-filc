#include "dawn/dawn_proc.h"
#include "dawn/dawn_thread_dispatch_proc.h"
#include "dawn/wire/client/webgpu.h"

_Static_assert(WGPUSType_CompatibilityModeLimits == 0x00020000, "compatibility range");
_Static_assert(WGPUSType_EmscriptenSurfaceSourceCanvasHTMLSelector == 0x00040000,
               "Emscripten range");
_Static_assert(WGPUSType_ExternalTextureBindingEntry == 0x00050001, "Dawn extension range");
_Static_assert(sizeof(WGPUTextureFormat) == sizeof(uint32_t), "enum ABI");
_Static_assert(sizeof(WGPUTextureUsage) == sizeof(uint64_t), "flags ABI");
_Static_assert(_Generic(&wgpuDawnWireClientDeviceCreateBuffer, WGPUProcDeviceCreateBuffer: 1,
                        default: 0), "wire client procedure signature");

struct WGPUDeviceImpl {
    unsigned int marker;
};

struct WGPUBufferImpl {
    unsigned int marker;
};

static struct WGPUDeviceImpl device = {1};
static struct WGPUBufferImpl buffer = {2};

static WGPUBuffer create_buffer(WGPUDevice receiver, const WGPUBufferDescriptor* descriptor)
{
    if (receiver != &device || !descriptor || descriptor->size != 64 ||
        descriptor->usage != WGPUBufferUsage_CopyDst)
        return NULL;
    return &buffer;
}

int main(void)
{
    WGPUTextureDescriptor texture = WGPU_TEXTURE_DESCRIPTOR_INIT;
    if (texture.nextInChain || texture.label.data || texture.label.length != WGPU_STRLEN ||
        texture.mipLevelCount != 1 || texture.sampleCount != 1 || texture.size.depthOrArrayLayers != 1)
        return 1;

    WGPUDawnCacheDeviceDescriptor cache = WGPU_DAWN_CACHE_DEVICE_DESCRIPTOR_INIT;
    if (cache.chain.next || cache.chain.sType != WGPUSType_DawnCacheDeviceDescriptor ||
        cache.loadDataFunction || cache.storeDataFunction || cache.functionUserdata)
        return 2;

    WGPUBufferMapCallbackInfo callback = WGPU_BUFFER_MAP_CALLBACK_INFO_INIT;
    if (callback.nextInChain || callback.callback || callback.userdata1 || callback.userdata2)
        return 3;

    DawnProcTable procs = {.deviceCreateBuffer = create_buffer};
    WGPUBufferDescriptor descriptor = WGPU_BUFFER_DESCRIPTOR_INIT;
    descriptor.size = 64;
    descriptor.usage = WGPUBufferUsage_CopyDst;
    dawnProcSetProcs(&procs);
    if (wgpuDeviceCreateBuffer(&device, &descriptor) != &buffer)
        return 4;

    dawnProcSetDefaultThreadProcs(&procs);
    if (dawnThreadDispatchProcTable.deviceCreateBuffer(&device, &descriptor) != &buffer)
        return 5;
    dawnProcSetDefaultThreadProcs(NULL);
    dawnProcSetProcs(NULL);
    return 0;
}
