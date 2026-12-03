#include "services/network/public/mojom/cors_origin_pattern.mojom-blink.h"
#include "services/network/public/mojom/cors_origin_pattern.mojom.h"
#include "services/service_manager/public/mojom/service.mojom-blink.h"
#include "services/service_manager/public/mojom/service.mojom.h"

#include <cstdint>
#include <type_traits>
#include <vector>

namespace ordinary = network::mojom;
namespace renderer = network::mojom::blink;
namespace service = service_manager::mojom;
namespace blink_service = service_manager::mojom::blink;

static_assert(std::is_same_v<decltype(ordinary::CorsOriginPattern::port), uint16_t>);
static_assert(std::is_same_v<ordinary::CorsPortMatchMode, renderer::CorsPortMatchMode>);
static_assert(std::is_same_v<decltype(ordinary::CorsOriginAccessPatterns::allow_patterns),
                            std::vector<ordinary::CorsOriginPatternPtr>>);
static_assert(std::is_same_v<decltype(renderer::CorsOriginAccessPatterns::block_patterns),
                            blink::Vector<renderer::CorsOriginPatternPtr>>);

static_assert(std::is_same_v<service::Service::OnStartCallback,
                            base::OnceCallback<void(mojo::PendingReceiver<service::Connector>,
                                                    mojo::PendingAssociatedReceiver<service::ServiceControl>)>>);
static_assert(std::is_same_v<blink_service::Service::OnStartCallback,
                            base::OnceCallback<void(mojo::PendingReceiver<blink_service::Connector>,
                                                    mojo::PendingAssociatedReceiver<blink_service::ServiceControl>)>>);
