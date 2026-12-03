#include "third_party/blink/public/common/features_generated.h"

#include <string_view>

int main()
{
    using namespace blink::features;
    const bool statusDefaults =
            kAccelerated2dCanvas.default_state == base::FEATURE_ENABLED_BY_DEFAULT &&
            kAISummarizationAPI.default_state == base::FEATURE_ENABLED_BY_DEFAULT &&
            kAISummarizationAPIForWorkers.default_state == base::FEATURE_DISABLED_BY_DEFAULT;
    const bool explicitDefaults =
            kBuiltInAIAPI.default_state == base::FEATURE_ENABLED_BY_DEFAULT &&
            kFencedFramesDefaultMode.default_state == base::FEATURE_DISABLED_BY_DEFAULT;
    const bool alias = std::string_view(kBackForwardCacheSendNotRestoredReasons.name) ==
            "BackForwardCacheSendNotRestoredReasons";
    return statusDefaults && explicitDefaults && alias ? 0 : 1;
}
