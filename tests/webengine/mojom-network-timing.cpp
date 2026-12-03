#include "services/network/public/mojom/load_timing_info.mojom-blink.h"
#include "services/network/public/mojom/load_timing_info.mojom.h"
#include "services/network/public/mojom/load_timing_internal_info.mojom-blink.h"
#include "services/network/public/mojom/network_types.mojom-blink.h"
#include "services/network/public/mojom/network_types.mojom.h"

#include <type_traits>

namespace ordinary = network::mojom;
namespace renderer = network::mojom::blink;

static_assert(std::is_same_v<ordinary::ConnectionInfo, mojo::NativeEnum>);
static_assert(std::is_same_v<renderer::EffectiveConnectionType, mojo::NativeEnum>);
static_assert(std::is_same_v<renderer::CTPolicyCompliance, mojo::NativeEnum>);
static_assert(std::is_same_v<decltype(renderer::LoadTimingInfo::request_start_time), base::Time>);
static_assert(std::is_same_v<decltype(renderer::LoadTimingInfo::receive_headers_end), base::TimeTicks>);
static_assert(std::is_same_v<decltype(renderer::LoadTimingInternalInfo::create_stream_delay),
                            base::TimeDelta>);

bool roundTripLoadTiming(net::LoadTimingInfo &source, net::LoadTimingInfo &destination)
{
    const auto bytes = ordinary::LoadTimingInfo::Serialize(&source);
    return renderer::LoadTimingInfo::Deserialize(bytes, &destination);
}
