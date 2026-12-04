#include "third_party/blink/public/common/frame/frame_ad_evidence_mojom_traits.h"
#include "third_party/blink/public/mojom/back_forward_cache_not_restored_reasons.mojom-blink.h"
#include "third_party/blink/public/mojom/back_forward_cache_not_restored_reasons.mojom.h"
#include "third_party/blink/public/mojom/frame/back_forward_cache_controller.mojom-blink.h"
#include "third_party/blink/public/mojom/navigation/renderer_content_settings.mojom.h"

#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

using Reasons = blink::mojom::BackForwardCacheNotRestoredReasons;
using Details = blink::mojom::SameOriginBfcacheNotRestoredDetails;
using BlinkReasons = blink::mojom::blink::BackForwardCacheNotRestoredReasons;
using BlinkDetails = blink::mojom::blink::SameOriginBfcacheNotRestoredDetails;
using BlinkReason = blink::mojom::blink::BFCacheBlockingDetailedReason;

static_assert(std::is_same_v<decltype(Reasons::src), std::optional<std::string>>);
static_assert(std::is_same_v<decltype(Details::children),
                             std::vector<blink::mojom::BackForwardCacheNotRestoredReasonsPtr>>);
static_assert(std::is_same_v<decltype(BlinkReasons::same_origin_details),
                             blink::mojom::blink::SameOriginBfcacheNotRestoredDetailsPtr>);
static_assert(std::is_same_v<decltype(BlinkDetails::children),
                             blink::Vector<blink::mojom::blink::BackForwardCacheNotRestoredReasonsPtr>>);
static_assert(std::is_same_v<decltype(BlinkReason::source), blink::mojom::blink::ScriptSourceLocationPtr>);
static_assert(static_cast<int>(blink::mojom::FilterListResult::kMatchedBlockingRule) == 3);
static_assert(std::is_same_v<decltype(blink::mojom::RendererContentSettings::allow_controlled_frame), bool>);

static_assert(requires(blink::mojom::blink::BackForwardCacheControllerHost& controller,
                       blink::mojom::blink::ScriptSourceLocationPtr source,
                       blink::Vector<blink::mojom::blink::BlockingDetailsPtr> details) {
    controller.EvictFromBackForwardCache(blink::mojom::blink::RendererEvictionReason::kJavaScriptExecution,
                                        std::move(source));
    controller.DidChangeBackForwardCacheDisablingFeatures(std::move(details));
});
