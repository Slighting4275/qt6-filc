#include "gpu/ipc/common/exported_shared_image.mojom-blink.h"
#include "gpu/ipc/common/exported_shared_image.mojom.h"
#include "gpu/ipc/common/sync_token.mojom-blink.h"
#include "gpu/ipc/common/sync_token.mojom.h"

#include <type_traits>

namespace ordinary = gpu::mojom;
namespace renderer = gpu::mojom::blink;

static_assert(std::is_same_v<decltype(ordinary::ExportedSharedImage::mailbox), gpu::Mailbox>);
static_assert(std::is_same_v<decltype(renderer::ExportedSharedImage::mailbox), gpu::Mailbox>);
static_assert(std::is_same_v<decltype(renderer::ExportedSharedImage::creation_sync_token),
                            gpu::SyncToken>);

bool roundTripSyncToken(gpu::SyncToken &source, gpu::SyncToken &destination)
{
    const auto bytes = ordinary::SyncToken::Serialize(&source);
    return renderer::SyncToken::Deserialize(bytes, &destination);
}
