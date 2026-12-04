#pragma once

#include <cstdint>

#define WGPU_EXPORT

struct WGPUDeviceImpl;
struct WGPUInstanceImpl;
using WGPUDevice = WGPUDeviceImpl*;
using WGPUInstance = WGPUInstanceImpl*;
using WGPUProc = void(*)();
struct WGPUInstanceDescriptor { std::uint32_t version; };
struct WGPUStringView { const char* data; };
struct WGPUAdapterInfo { WGPUStringView description; };

extern "C" {
WGPUInstance wgpuCreateInstance(const WGPUInstanceDescriptor*);
WGPUProc wgpuGetProcAddress(WGPUStringView);
void wgpuAdapterInfoFreeMembers(WGPUAdapterInfo);
std::uint32_t wgpuDeviceGetId(WGPUDevice);
void wgpuDeviceAddRef(WGPUDevice);
void wgpuDeviceRelease(WGPUDevice);
void wgpuInstanceAddRef(WGPUInstance);
void wgpuInstanceRelease(WGPUInstance);
}
