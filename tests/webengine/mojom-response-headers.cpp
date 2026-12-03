#include "services/network/public/mojom/early_hints.mojom-blink.h"
#include "services/network/public/mojom/ip_endpoint.mojom.h"
#include "services/network/public/mojom/parsed_headers.mojom-blink.h"
#include "services/network/public/mojom/parsed_request_cookie.mojom-blink.h"
#include "services/network/public/mojom/parsed_request_cookie.mojom.h"

#include <type_traits>

namespace ordinary = network::mojom;
namespace renderer = network::mojom::blink;

static_assert(std::is_same_v<decltype(renderer::EarlyHints::referrer_policy), ordinary::ReferrerPolicy>);
static_assert(std::is_same_v<decltype(renderer::ParsedHeaders::cross_origin_opener_policy),
                            network::CrossOriginOpenerPolicy>);
static_assert(std::is_same_v<decltype(ordinary::IPEndPoint::address), net::IPAddress>);

bool roundTripParsedRequestCookie(net::cookie_util::ParsedRequestCookie &source,
                                 net::cookie_util::ParsedRequestCookie &destination)
{
    const auto bytes = ordinary::ParsedRequestCookie::Serialize(&source);
    return renderer::ParsedRequestCookie::Deserialize(bytes, &destination);
}
