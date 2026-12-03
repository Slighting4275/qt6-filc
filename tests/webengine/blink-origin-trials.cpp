#include "third_party/blink/public/common/origin_trials/origin_trials.h"
#include "third_party/blink/public/mojom/origin_trials/origin_trial_feature.mojom-shared.h"

#include <algorithm>

int main()
{
    using namespace blink::origin_trials;
    using blink::mojom::OriginTrialFeature;

    if (!IsTrialValid("Frobulate") || IsTrialValid("NoSuchOriginTrial") ||
            IsTrialEnabledForInsecureContext("NoSuchOriginTrial") ||
            IsTrialEnabledForThirdPartyOrigins("NoSuchOriginTrial") ||
            IsTrialEnabledForBrowserProcessReadAccess("NoSuchOriginTrial")) {
        return 1;
    }
    if (!IsTrialEnabledForInsecureContext("FrobulateDeprecation") ||
            IsTrialEnabledForInsecureContext("Frobulate") ||
            !IsDeprecationTrial("FrobulateDeprecation") || IsDeprecationTrial("Frobulate") ||
            !IsTrialEnabledForThirdPartyOrigins("FrobulateThirdParty") ||
            IsTrialEnabledForThirdPartyOrigins("Frobulate") ||
            !IsTrialEnabledForBrowserProcessReadAccess("FrobulateBrowserReadWrite") ||
            IsTrialEnabledForBrowserProcessReadAccess("Frobulate")) {
        return 2;
    }

    const auto multimodal = FeaturesForTrial("AIPromptAPIMultimodalInput");
    if (multimodal.size() != 3 ||
            !std::ranges::contains(multimodal, OriginTrialFeature::kAIPromptAPI) ||
            !std::ranges::contains(multimodal, OriginTrialFeature::kAIPromptAPIMultimodalInput) ||
            !std::ranges::contains(multimodal, OriginTrialFeature::kBuiltInAIAPI)) {
        return 3;
    }
    const auto implied = GetImpliedFeatures(OriginTrialFeature::kOriginTrialsSampleAPI);
    if (!std::ranges::contains(implied, OriginTrialFeature::kOriginTrialsSampleAPIImplied) ||
            !FeatureEnabledForOS(OriginTrialFeature::kAIPromptAPIMultimodalInput) ||
            FeatureEnabledForOS(OriginTrialFeature::kOriginTrialsSampleAPIInvalidOS) ||
            FeatureEnabledForOS(OriginTrialFeature::kSharedWorker)) {
        return 4;
    }
    return 0;
}
