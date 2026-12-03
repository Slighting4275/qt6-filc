#include "services/network/public/cpp/url_request_param_mojom_traits.h"
#include "services/network/public/mojom/referrer_policy.mojom-blink.h"
#include "services/network/public/mojom/referrer_policy.mojom.h"
#include "services/network/public/mojom/request_priority.mojom-blink.h"
#include "services/network/public/mojom/request_priority.mojom.h"

#include <type_traits>

using network::mojom::FetchPriorityAttribute;
using network::mojom::ReferrerPolicy;
using network::mojom::RequestPriority;
using network::mojom::URLRequestReferrerPolicy;

static_assert(std::is_same_v<network::mojom::blink::ReferrerPolicy, ReferrerPolicy>);
static_assert(std::is_same_v<network::mojom::blink::RequestPriority, RequestPriority>);
static_assert(static_cast<int>(ReferrerPolicy::kDefault) == 1);
static_assert(static_cast<int>(RequestPriority::kHighest) == 5);
static_assert(static_cast<int>(FetchPriorityAttribute::kAuto) == 1);

int main()
{
    using Priority = mojo::EnumTraits<RequestPriority, net::RequestPriority>;
    using Referrer = mojo::EnumTraits<URLRequestReferrerPolicy, net::ReferrerPolicy>;
    net::RequestPriority priority = net::IDLE;
    net::ReferrerPolicy referrer = net::ReferrerPolicy::NEVER_CLEAR;
    return Priority::ToMojom(net::HIGHEST) == RequestPriority::kHighest &&
            Priority::FromMojom(RequestPriority::kLow, &priority) && priority == net::LOW &&
            Referrer::ToMojom(net::ReferrerPolicy::NO_REFERRER) == URLRequestReferrerPolicy::kNoReferrer &&
            Referrer::FromMojom(URLRequestReferrerPolicy::kOrigin, &referrer) &&
            referrer == net::ReferrerPolicy::ORIGIN ? 0 : 1;
}
