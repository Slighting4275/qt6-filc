#include "services/network/public/mojom/proxy_config_with_annotation.mojom-blink.h"
#include "services/network/public/mojom/proxy_config_with_annotation.mojom.h"

#include <type_traits>

namespace ordinary = network::mojom;
namespace renderer = network::mojom::blink;

static_assert(std::is_same_v<decltype(renderer::ProxyConfigWithAnnotation::traffic_annotation),
                            net::MutableNetworkTrafficAnnotationTag>);
static_assert(std::is_invocable_v<decltype(&ordinary::ProxyConfigClient::OnProxyConfigUpdated),
                                  ordinary::ProxyConfigClient &, const net::ProxyConfigWithAnnotation &>);
static_assert(std::is_invocable_v<decltype(&renderer::ProxyConfigClient::OnProxyConfigUpdated),
                                  renderer::ProxyConfigClient &, renderer::ProxyConfigWithAnnotationPtr>);

bool roundTripTrafficAnnotation(net::MutableNetworkTrafficAnnotationTag &tag)
{
    const auto bytes = ordinary::MutableNetworkTrafficAnnotationTag::Serialize(&tag);
    net::MutableNetworkTrafficAnnotationTag decoded;
    return ordinary::MutableNetworkTrafficAnnotationTag::Deserialize(bytes, &decoded)
            && decoded.unique_id_hash_code == tag.unique_id_hash_code;
}
