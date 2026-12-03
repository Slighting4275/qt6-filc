#include "services/network/public/mojom/url_loader.mojom-blink.h"
#include "services/network/public/mojom/url_loader.mojom.h"
#include "services/network/public/mojom/url_response_head.mojom-blink.h"
#include "services/network/public/mojom/url_response_head.mojom.h"

#include <type_traits>

namespace ordinary = network::mojom;
namespace renderer = network::mojom::blink;

static_assert(ordinary::URLLoader::kClientDisconnectReason == 1);
static_assert(renderer::URLLoader::kClientDisconnectReason == 1);
static_assert(std::is_same_v<decltype(ordinary::URLResponseHead::headers),
                            scoped_refptr<net::HttpResponseHeaders>>);
static_assert(std::is_same_v<decltype(renderer::URLResponseHead::headers),
                            mojo::native::NativeStructPtr>);
static_assert(std::is_same_v<decltype(renderer::URLLoaderClientEndpoints::url_loader),
                            mojo::PendingRemote<renderer::URLLoader>>);
static_assert(std::is_same_v<decltype(renderer::URLLoaderClientEndpoints::url_loader_client),
                            mojo::PendingReceiver<renderer::URLLoaderClient>>);

void completeLoad(renderer::URLLoaderClient &client, const network::URLLoaderCompletionStatus &status)
{
    client.OnComplete(status);
}
