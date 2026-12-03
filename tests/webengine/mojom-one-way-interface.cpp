#include "gpu/ipc/common/shared_image_pool_client_interface.mojom-blink.h"
#include "gpu/ipc/common/shared_image_pool_client_interface.mojom.h"
#include "gpu/ipc/common/shared_image_pool_client_interface.mojom-test-utils.h"
#include "mojo/public/cpp/bindings/receiver.h"
#include "mojo/public/cpp/bindings/remote.h"

#include <type_traits>
#include <utility>

using PoolClient = gpu::mojom::SharedImagePoolClientInterface;
using BlinkPoolClient = gpu::mojom::blink::SharedImagePoolClientInterface;

static_assert(std::is_same_v<PoolClient::Base_, BlinkPoolClient::Base_>);
static_assert(std::is_same_v<PoolClient::ResponseValidator_, mojo::PassThroughFilter>);
static_assert(PoolClient::kOnClearPoolMinVersion == 0);

void compilePoolClient(
        PoolClient &implementation, mojo::PendingReceiver<PoolClient> pendingReceiver,
        mojo::PendingRemote<PoolClient> pendingRemote)
{
    mojo::Receiver<PoolClient> receiver(&implementation, std::move(pendingReceiver));
    mojo::Remote<PoolClient> sender(std::move(pendingRemote));
    sender->OnClearPool();
}

void compileBlinkPoolClient(mojo::Remote<BlinkPoolClient> &sender)
{
    sender->OnClearPool();
}
