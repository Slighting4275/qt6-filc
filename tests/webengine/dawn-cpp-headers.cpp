#include <cassert>
#include <type_traits>

#ifdef QT_FILC_TEST_DAWN_WIRE
#include "dawn/wire/client/webgpu_cpp.h"
#define wgpuBufferAddRef wgpuDawnWireClientBufferAddRef
#define wgpuBufferRelease wgpuDawnWireClientBufferRelease
#define wgpuBufferGetSize wgpuDawnWireClientBufferGetSize
#define wgpuBufferSetLabel wgpuDawnWireClientBufferSetLabel
#define wgpuBufferMapAsync wgpuDawnWireClientBufferMapAsync
#define wgpuDeviceAddRef wgpuDawnWireClientDeviceAddRef
#define wgpuDeviceRelease wgpuDawnWireClientDeviceRelease
static_assert(std::is_same_v<wgpu::Buffer, wgpu::dawn::wire::client::Buffer>);
#else
#include "dawn/webgpu_cpp_print.h"
#endif

#include <cstddef>
#include <iostream>
#include <sstream>

static_assert(sizeof(wgpu::ChainedStruct) == sizeof(WGPUChainedStruct));
static_assert(alignof(wgpu::ChainedStructOut) == alignof(WGPUChainedStruct));
static_assert(offsetof(wgpu::ChainedStruct, sType) == offsetof(WGPUChainedStruct, sType));
static_assert(static_cast<uint32_t>(wgpu::TextureDimension::e2D) == WGPUTextureDimension_2D);

struct WGPUBufferImpl {
    int references = 0;
    std::string label;
};

struct WGPUDeviceImpl {
    unsigned references = 1;
};

void wgpuDeviceAddRef(WGPUDevice device) { ++device->references; }
void wgpuDeviceRelease(WGPUDevice device) { --device->references; }

void wgpuBufferAddRef(WGPUBuffer buffer) { ++buffer->references; }
void wgpuBufferRelease(WGPUBuffer buffer) { --buffer->references; }
uint64_t wgpuBufferGetSize(WGPUBuffer buffer) { return buffer->label.size(); }
void wgpuBufferSetLabel(WGPUBuffer buffer, WGPUStringView label) {
    buffer->label.assign(label.data, label.length);
}
WGPUFuture wgpuBufferMapAsync(WGPUBuffer, WGPUMapMode mode, size_t offset, size_t size,
                            WGPUBufferMapCallbackInfo info) {
    assert(mode == WGPUMapMode_Read && offset == 8 && size == 16);
    assert(info.mode == WGPUCallbackMode_AllowSpontaneous);
    const char reply[] = {'m', 'a', 'p', 'p', 'e', 'd'};
    info.callback(WGPUMapAsyncStatus_Success, {reply, sizeof(reply)}, info.userdata1, info.userdata2);
    return {42};
}

void CountMapping(wgpu::MapAsyncStatus status, wgpu::StringView message, unsigned* count) {
    assert(status == wgpu::MapAsyncStatus::Success && std::string_view(message) == "mapped");
    ++*count;
}

int main()
{
    assert(wgpu::StringView().IsUndefined());
    assert(std::string_view(wgpu::StringView("length via sentinel")) == "length via sentinel");
    assert(std::hash<wgpu::Bool>()(true) == std::hash<bool>()(true));
    using MaybeBool = std::optional<bool>;
    assert(wgpu::OptionalBool::Undefined.operator MaybeBool() == std::nullopt);
    assert(wgpu::OptionalBool::True.operator MaybeBool() == true);
    wgpu::TextureDescriptor texture{};
    assert(texture.mipLevelCount == 1 && texture.sampleCount == 1 && texture.size.depthOrArrayLayers == 1);
    wgpu::BindGroupLayoutEntry binding{};
    assert(binding.buffer.type == wgpu::BufferBindingType::BindingNotUsed);
    wgpu::ShaderSourceWGSL shader{wgpu::ShaderSourceWGSL::Init{nullptr, "test shader"}};
    const WGPUShaderSourceWGSL& c_shader = shader;
    assert(c_shader.chain.sType == WGPUSType_ShaderSourceWGSL);
    assert(std::string_view(c_shader.code.data) == "test shader");
    WGPUDeviceImpl device{};
    WGPUDevice device_handle = &device;
    wgpu::DeviceDescriptor descriptor{wgpu::DeviceDescriptor::Init{nullptr, "renderer"}};
    unsigned device_events = 0;
    descriptor.SetDeviceLostCallback(wgpu::CallbackMode::AllowSpontaneous,
            [&](const wgpu::Device& borrowed, wgpu::DeviceLostReason reason, wgpu::StringView message) {
                assert(borrowed.Get() == &device && device.references == 1);
                assert(reason == wgpu::DeviceLostReason::Destroyed && std::string_view(message) == "closed");
                ++device_events;
            });
    descriptor.SetUncapturedErrorCallback(
            [](const wgpu::Device& borrowed, wgpu::ErrorType error, wgpu::StringView, unsigned* count) {
                assert(borrowed.Get()->references == 1 && error == wgpu::ErrorType::Validation);
                ++*count;
            }, &device_events);
    const WGPUDeviceDescriptor& c_descriptor = descriptor;
    const auto lost = c_descriptor.deviceLostCallbackInfo;
    assert(lost.mode == WGPUCallbackMode_AllowSpontaneous);
    lost.callback(&device_handle, WGPUDeviceLostReason_Destroyed, {"closed", 6}, lost.userdata1, lost.userdata2);
    const auto uncaptured = c_descriptor.uncapturedErrorCallbackInfo;
    uncaptured.callback(&device_handle, WGPUErrorType_Validation, {"", 0}, uncaptured.userdata1, uncaptured.userdata2);
    assert(device_events == 2 && device.references == 1);
    WGPUBufferImpl raw;
    {
        wgpu::Buffer handle(&raw);
        assert(raw.references == 1);
        handle.SetLabel({"selected", 4});
        assert(handle.GetSize() == 4 && raw.label == "sele");
        unsigned mappings = 0;
        const auto typed = handle.MapAsync(wgpu::MapMode::Read, 8, 16, wgpu::CallbackMode::AllowSpontaneous,
                                           CountMapping, &mappings);
        assert(typed.id == 42 && mappings == 1);
        const auto capture = handle.MapAsync(wgpu::MapMode::Read, 8, 16, wgpu::CallbackMode::AllowSpontaneous,
                [&mappings](wgpu::MapAsyncStatus status, wgpu::StringView message) {
                    CountMapping(status, message, &mappings);
                });
        assert(capture.id == 42 && mappings == 2);
        handle.MapAsync(wgpu::MapMode::Read, 8, 16, wgpu::CallbackMode::AllowSpontaneous,
                [](wgpu::MapAsyncStatus status, const char* message, unsigned* count) {
                    assert(status == wgpu::MapAsyncStatus::Success && std::string_view(message) == "mapped");
                    ++*count;
                }, &mappings);
        assert(mappings == 3);
        auto copy = handle;
        assert(raw.references == 2);
        auto moved = std::move(copy);
        assert(!copy && moved != nullptr && raw.references == 2);
        assert(handle.Get() == moved.Get());
        moved = nullptr;
        assert(raw.references == 1);
    }
    assert(raw.references == 0);
#ifndef QT_FILC_TEST_DAWN_WIRE
    std::ostringstream names;
    names << wgpu::TextureDimension::e2D << ' '
          << static_cast<wgpu::BufferUsage>(wgpu::BufferUsage::CopySrc | wgpu::BufferUsage::CopyDst) << ' '
          << wgpu::ColorWriteMask::None << ' '
          << wgpu::StringView{"ready", 5};
    if (names.str() != "TextureDimension::e2D BufferUsage::(CopySrc|CopyDst) ColorWriteMask::None ready") {
        std::cerr << names.str() << '\n';
        return 1;
    }
#endif
}
