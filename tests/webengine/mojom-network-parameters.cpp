#include "services/network/public/mojom/network_param.mojom-blink.h"
#include "services/network/public/mojom/network_param.mojom.h"

#include <type_traits>

namespace ordinary = network::mojom;
namespace renderer = network::mojom::blink;

static_assert(std::is_same_v<ordinary::AuthCredentialsDataView, mojo::native::NativeStructDataView>);
static_assert(std::is_same_v<ordinary::HttpResponseHeadersPtr, mojo::native::NativeStructPtr>);
static_assert(std::is_same_v<renderer::X509CertificatePtr, mojo::native::NativeStructPtr>);
static_assert(std::is_same_v<decltype(ordinary::ProxyServer::scheme), net::ProxyServer::Scheme>);
static_assert(std::is_same_v<decltype(renderer::ProxyServer::scheme), renderer::ProxyScheme>);

bool roundTripProxyChain(net::ProxyChain &source, net::ProxyChain &destination)
{
    const auto bytes = ordinary::ProxyChain::Serialize(&source);
    return renderer::ProxyChain::Deserialize(bytes, &destination);
}
