#include "third_party/blink/public/mojom/conversions/conversions.mojom-blink.h"
#include "third_party/blink/public/mojom/conversions/conversions.mojom.h"

#include <type_traits>

namespace ordinary = blink::mojom;
namespace renderer = blink::mojom::blink;
namespace attribution = attribution_reporting::mojom;

static_assert(std::is_invocable_v<decltype(&ordinary::AttributionHost::RegisterNavigationDataHost),
                                  ordinary::AttributionHost &,
                                  mojo::PendingReceiver<attribution::DataHost>,
                                  const blink::AttributionSrcToken &>);
static_assert(std::is_invocable_v<decltype(&renderer::AttributionHost::RegisterNavigationDataHost),
                                  renderer::AttributionHost &,
                                  mojo::PendingReceiver<attribution::blink::DataHost>,
                                  const blink::AttributionSrcToken &>);

bool roundTripImpression(blink::Impression &source, blink::Impression &destination)
{
    const auto bytes = ordinary::Impression::Serialize(&source);
    return renderer::Impression::Deserialize(bytes, &destination);
}
