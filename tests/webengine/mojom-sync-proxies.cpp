#include "device/gamepad/public/mojom/gamepad.mojom-blink.h"
#include "device/gamepad/public/mojom/gamepad.mojom.h"
#include "mojo/public/cpp/bindings/remote.h"
#include "sync.mojom-blink-test-utils.h"
#include "sync.mojom-test-utils.h"

#include <iterator>

using Monitor = device::mojom::GamepadMonitor;
using BlinkMonitor = device::mojom::blink::GamepadMonitor;
using SyncPort = qt_filc_sync::test::SyncPort;
using BlinkSyncPort = qt_filc_sync::test::blink::SyncPort;

static_assert(std::size(Monitor::kSyncMethodOrdinals) == 2);
static_assert(Monitor::kSyncMethodOrdinals[0] ==
              static_cast<uint32_t>(device::mojom::messages::GamepadMonitor::kGamepadStartPolling));
static_assert(Monitor::kSyncMethodOrdinals[1] ==
              static_cast<uint32_t>(device::mojom::messages::GamepadMonitor::kGamepadStopPolling));
static_assert(BlinkMonitor::kSyncMethodOrdinals[0] == Monitor::kSyncMethodOrdinals[0]);
static_assert(!Monitor::HasUninterruptableMethods_ && !BlinkMonitor::HasUninterruptableMethods_);
static_assert(SyncPort::HasUninterruptableMethods_ && BlinkSyncPort::HasUninterruptableMethods_);

bool pollGamepad(mojo::Remote<Monitor> &remote)
{
    base::ReadOnlySharedMemoryRegion memory;
    return remote->GamepadStartPolling(&memory) && remote->GamepadStopPolling();
}

bool pollBlinkGamepad(mojo::Remote<BlinkMonitor> &remote)
{
    base::ReadOnlySharedMemoryRegion memory;
    return remote->GamepadStartPolling(&memory) && remote->GamepadStopPolling();
}

bool exchangeSync(qt_filc_sync::test::SyncPortInterceptorForTesting &interceptor)
{
    std::string text;
    bool accepted = false;
    return interceptor.Exchange(7, &text, &accepted) && interceptor.Flush();
}

bool exchangeBlinkSync(qt_filc_sync::test::blink::SyncPortInterceptorForTesting &interceptor)
{
    blink::String text;
    bool accepted = false;
    return interceptor.Exchange(7, &text, &accepted) && interceptor.Flush();
}
