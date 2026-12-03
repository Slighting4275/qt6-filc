#include "third_party/blink/public/platform/web_runtime_features_base.h"
#include "third_party/blink/renderer/platform/runtime_enabled_features.h"
#include "third_party/blink/renderer/platform/testing/runtime_enabled_features_test_helpers.h"

#include "mojom-module-reader.h"

int main(int argc, char **argv)
{
    using blink::RuntimeEnabledFeatures;
    using blink::WebRuntimeFeaturesBase;
    if (argc != 2)
        return 1;

    const auto bytes = mojom_module_test::readFile(argv[1]);
    mojom_module_test::ModuleReader metadata(bytes);
    const auto root = metadata.read();
    const auto inTrial = [&](std::string_view name) {
        return metadata.at(metadata.property(metadata.property(root, name), "in_origin_trial")).number == 1;
    };
    if (inTrial("Accelerated2dCanvas") || !inTrial("OriginTrialsSampleAPI") ||
            !inTrial("OriginTrialsSampleAPIDependent")) {
        return 2;
    }

    if (!RuntimeEnabledFeatures::Accelerated2dCanvasEnabled() ||
            RuntimeEnabledFeatures::IsFeatureEnabledFromString("AISummarizationAPIForWorkers") ||
            RuntimeEnabledFeatures::TestFeatureImpliedEnabled()) {
        return 3;
    }
    {
        const blink::ScopedTestFeatureForTest testEnabled(true);
        if (!RuntimeEnabledFeatures::TestFeatureImpliedEnabled())
            return 4;
    }
    if (RuntimeEnabledFeatures::TestFeatureImpliedEnabled() ||
            RuntimeEnabledFeatures::TestFeatureProtectedEnabled()) {
        return 5;
    }
    {
        const blink::ScopedTestFeatureProtectedForTest protectedEnabled(true);
        if (!RuntimeEnabledFeatures::TestFeatureProtectedEnabled())
            return 6;
    }
    if (RuntimeEnabledFeatures::TestFeatureProtectedEnabled())
        return 7;

    const blink::ScopedOriginTrialsSampleAPIDependentForTest dependent(true);
    if (RuntimeEnabledFeatures::OriginTrialsSampleAPIDependentEnabledByRuntimeFlag())
        return 8;
    RuntimeEnabledFeatures::Backup saved;
    WebRuntimeFeaturesBase::EnableOriginTrialsSampleAPI(true);
    if (!WebRuntimeFeaturesBase::IsOriginTrialsSampleAPIEnabledByRuntimeFlag() ||
            !RuntimeEnabledFeatures::OriginTrialsSampleAPIDependentEnabledByRuntimeFlag()) {
        return 9;
    }
    saved.Restore();
    return RuntimeEnabledFeatures::OriginTrialsSampleAPIDependentEnabledByRuntimeFlag() ? 10 : 0;
}
