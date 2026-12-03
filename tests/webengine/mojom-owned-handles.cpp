#include "services/network/public/mojom/transferable_socket.mojom.h"
#include "ui/gfx/mojom/gpu_fence_handle.mojom-blink.h"
#include "ui/gfx/mojom/gpu_fence_handle.mojom.h"

#include <type_traits>

using Fence = gfx::mojom::GpuFenceHandle;
using BlinkFence = gfx::mojom::blink::GpuFenceHandle;
using Socket = network::mojom::TransferableSocket;

static_assert(std::is_same_v<decltype(Fence::native_fd), mojo::PlatformHandle>);
static_assert(std::is_same_v<decltype(BlinkFence::native_fd), mojo::PlatformHandle>);
static_assert(std::is_same_v<decltype(Socket::socket), mojo::PlatformHandle>);
static_assert(!std::is_copy_constructible_v<mojo::PlatformHandle>);
static_assert(sizeof(Fence::Data_) == 16);
static_assert(sizeof(Socket::Data_) == 16);

void compileOwnedHandles(mojo::Message &message, gfx::GpuFenceHandle &native,
                         gfx::mojom::GpuFenceHandlePtr &ordinary,
                         gfx::mojom::blink::GpuFenceHandlePtr &blink)
{
    using namespace mojo::internal;
    using gfx::mojom::GpuFenceHandleDataView;

    MessageFragment<Fence::Data_> fragment(message);
    Serialize<GpuFenceHandleDataView>(native, fragment);
    Serialize<GpuFenceHandleDataView, SendValidation::kWarning>(ordinary, fragment);
    Serialize<GpuFenceHandleDataView, SendValidation::kWarning>(blink, fragment);
    Deserialize<GpuFenceHandleDataView>(fragment.data(), &ordinary, &message);
}
