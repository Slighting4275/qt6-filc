#include "third_party/blink/public/mojom/frame/reporting_observer.mojom-blink.h"
#include "third_party/blink/public/mojom/loader/keep_alive_handle_factory.mojom-blink.h"
#include "third_party/blink/public/mojom/loader/referrer.mojom-blink.h"
#include "third_party/blink/public/mojom/loader/referrer.mojom.h"
#include "third_party/blink/public/mojom/navigation/navigation_policy.mojom-blink.h"
#include "third_party/blink/public/mojom/navigation/navigation_policy.mojom.h"
#include "third_party/blink/public/mojom/scroll/scroll_into_view_params.mojom-blink.h"

#include <type_traits>
#include <utility>

namespace ordinary = blink::mojom;
namespace renderer = blink::mojom::blink;

static_assert(std::is_same_v<decltype(ordinary::Referrer::url), GURL>);
static_assert(std::is_same_v<decltype(renderer::Referrer::url), blink::KURL>);
static_assert(std::is_same_v<decltype(renderer::ScrollIntoViewParams::for_focused_editable),
                            renderer::FocusedEditableParamsPtr>);
static_assert(static_cast<int>(renderer::ScrollAlignment::Behavior::kClosestEdge) == 6);

bool roundTripNavigationPolicy(blink::NavigationDownloadPolicy &source,
                               blink::NavigationDownloadPolicy &destination)
{
    const auto bytes = ordinary::NavigationDownloadPolicy::Serialize(&source);
    return renderer::NavigationDownloadPolicy::Deserialize(bytes, &destination);
}

void issuedHandle(renderer::KeepAliveHandleFactory &factory,
                  mojo::PendingReceiver<renderer::KeepAliveHandle> receiver)
{
    factory.IssueKeepAliveHandle(std::move(receiver));
}
