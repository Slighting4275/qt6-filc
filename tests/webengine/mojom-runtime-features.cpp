#include "services/webnn/public/mojom/features.mojom-features.h"
#include "ui/accessibility/ax_features.mojom-features.h"

#include <array>
#include <string_view>

int main()
{
    using namespace ax::mojom::features;
    using namespace webnn::mojom::features;

    struct Expected {
        const base::Feature &feature;
        std::string_view name;
        base::FeatureState state;
    };
    const std::array<Expected, 5> expected{{
        {kScreenAIMainContentExtractionEnabled, "ScreenAIMainContentExtractionEnabled",
         base::FEATURE_ENABLED_BY_DEFAULT},
        {kScreenAIOCREnabled, "ScreenAIOCREnabled", base::FEATURE_ENABLED_BY_DEFAULT},
        {kReadAnythingDocsIntegration, "ReadAnythingDocsIntegration", base::FEATURE_DISABLED_BY_DEFAULT},
        {kWebMachineLearningNeuralNetwork, "WebMachineLearningNeuralNetwork",
         base::FEATURE_DISABLED_BY_DEFAULT},
        {kExperimentalWebMachineLearningNeuralNetwork, "ExperimentalWebMachineLearningNeuralNetwork",
         base::FEATURE_DISABLED_BY_DEFAULT}
    }};
    for (const auto &[feature, name, state] : expected)
        if (!feature.name || feature.name != name || feature.default_state != state)
            return 1;
}
