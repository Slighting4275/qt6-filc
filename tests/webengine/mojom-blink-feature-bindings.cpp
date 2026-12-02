#include "third_party/blink/public/mojom/origin_trials/origin_trial_feature.mojom-blink.h"
#include "third_party/blink/public/mojom/origin_trials/origin_trial_feature.mojom.h"
#include "third_party/blink/public/mojom/runtime_feature_state/runtime_feature.mojom-blink.h"
#include "third_party/blink/public/mojom/runtime_feature_state/runtime_feature.mojom.h"

#include <iostream>
#include <type_traits>

#if !defined(BLINK_COMMON_EXPORT) || !defined(PLATFORM_EXPORT)
#error The generated variants must include Blink's export headers.
#endif

namespace {

int unknown_values = 0;

} // namespace

namespace mojo::internal {

void ReportValidationError(ValidationContext *, ValidationError error, const char *)
{
    if (error == VALIDATION_ERROR_UNKNOWN_ENUM_VALUE)
        ++unknown_values;
}

} // namespace mojo::internal

int main()
{
    using blink::mojom::OriginTrialFeature;
    using blink::mojom::RuntimeFeature;
    using blink::mojom::internal::OriginTrialFeature_Data;
    using blink::mojom::internal::RuntimeFeature_Data;

    static_assert(std::is_same_v<OriginTrialFeature, blink::mojom::blink::OriginTrialFeature>);
    static_assert(std::is_same_v<RuntimeFeature, blink::mojom::blink::RuntimeFeature>);
    static_assert(static_cast<int32_t>(OriginTrialFeature::kNonExisting) == 0);
    static_assert(static_cast<int32_t>(OriginTrialFeature::kAdInterestGroupAPI) == 1);
    static_assert(static_cast<int32_t>(RuntimeFeature::kBlinkExtensionChromeOS) == 0);
    static_assert(static_cast<int32_t>(RuntimeFeature::kThirdPartyStoragePartitioningUserBypass) == 7);

    if (!OriginTrialFeature_Data::Validate(1, nullptr) || !RuntimeFeature_Data::Validate(7, nullptr)
        || OriginTrialFeature_Data::Validate(-1, nullptr) || RuntimeFeature_Data::Validate(8, nullptr)
        || unknown_values != 2) {
        return 1;
    }
    std::cout << "Generated Blink feature bindings share the expected closed enum types and ordinals\n";
}
