#include "services/network/public/mojom/service_worker_router_info.mojom-blink.h"
#include "services/network/public/mojom/service_worker_router_info.mojom.h"
#include "services/network/public/mojom/url_loader_completion_status.mojom-blink.h"
#include "services/network/public/mojom/url_loader_completion_status.mojom.h"

#include <cstdint>
#include <optional>
#include <type_traits>

namespace ordinary = network::mojom;
namespace renderer = network::mojom::blink;

static_assert(std::is_same_v<decltype(ordinary::ServiceWorkerRouterInfo::rule_id_matched),
                            std::optional<uint32_t>>);
static_assert(std::is_same_v<decltype(renderer::ServiceWorkerRouterInfo::rule_id_matched),
                            std::optional<uint32_t>>);
static_assert(std::is_same_v<decltype(ordinary::URLLoaderCompletionStatus::cors_error_status),
                            std::optional<network::CorsErrorStatus>>);

bool roundTripLoaderStatus(network::URLLoaderCompletionStatus &source,
                           network::URLLoaderCompletionStatus &destination)
{
    const auto bytes = ordinary::URLLoaderCompletionStatus::Serialize(&source);
    return renderer::URLLoaderCompletionStatus::Deserialize(bytes, &destination);
}
