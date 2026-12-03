#include "services/network/public/mojom/url_loader_factory.mojom-blink.h"
#include "services/network/public/mojom/url_loader_factory.mojom.h"
#include "services/network/public/mojom/url_request.mojom.h"

#include <type_traits>

namespace ordinary = network::mojom;
namespace renderer = network::mojom::blink;

template <typename Factory, typename Loader, typename Client, typename Request>
using StartLoader = void (Factory::*)(mojo::PendingReceiver<Loader>, int32_t, uint32_t, Request,
                                      mojo::PendingRemote<Client>,
                                      const net::MutableNetworkTrafficAnnotationTag &);

template <typename Factory, typename Loader, typename Client>
constexpr bool hasRequestOverloads = requires {
    static_cast<StartLoader<Factory, Loader, Client, const network::ResourceRequest &>>(
            &Factory::CreateLoaderAndStart);
    static_cast<StartLoader<Factory, Loader, Client, network::ResourceRequest &>>(
            &Factory::CreateLoaderAndStart);
};

static_assert(hasRequestOverloads<ordinary::URLLoaderFactory, ordinary::URLLoader,
                                 ordinary::URLLoaderClient>);
static_assert(hasRequestOverloads<renderer::URLLoaderFactory, renderer::URLLoader,
                                 renderer::URLLoaderClient>);

bool roundTripRequest(network::ResourceRequest &request)
{
    auto message = ordinary::URLRequest::SerializeAsMessage(&request);
    network::ResourceRequest decoded;
    return ordinary::URLRequest::DeserializeFromMessage(std::move(message), &decoded)
            && decoded.method == request.method;
}
