#pragma once

#include <webgpu/webgpu.h>

struct DawnProcTable {
  decltype(&wgpuCreateInstance) createInstance;
  decltype(&wgpuGetProcAddress) getProcAddress;
  decltype(&wgpuAdapterInfoFreeMembers) adapterInfoFreeMembers;
  decltype(&wgpuDeviceGetId) deviceGetId;
  decltype(&wgpuDeviceAddRef) deviceAddRef;
  decltype(&wgpuDeviceRelease) deviceRelease;
  decltype(&wgpuInstanceAddRef) instanceAddRef;
  decltype(&wgpuInstanceRelease) instanceRelease;
};
