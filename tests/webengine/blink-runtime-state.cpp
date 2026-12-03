#include "third_party/blink/public/common/runtime_feature_state/runtime_feature_state_context.h"

#include <type_traits>

using blink::RuntimeFeatureStateContext;
using blink::RuntimeFeatureStateReadContext;
using blink::mojom::RuntimeFeature;

template<typename Context>
concept CanSetTestFeature = requires(Context &context) {
    context.SetTestFeatureEnabled(true);
};

static_assert(CanSetTestFeature<RuntimeFeatureStateContext>);
static_assert(!CanSetTestFeature<RuntimeFeatureStateReadContext>);
static_assert(!std::is_default_constructible_v<RuntimeFeatureStateReadContext>);

int main()
{
    RuntimeFeatureStateContext context;
    const auto &view = static_cast<const RuntimeFeatureStateReadContext &>(context);
    if (view.IsTestFeatureEnabled() || view.IsCanvasInterventionsEnabled() ||
            !view.GetFeatureOverrides().empty()) {
        return 1;
    }
    context.SetTestFeatureEnabled(true);
    context.SetCanvasInterventionsEnabled(true);
    context.SetCanvasInterventionsEnabled(false);
    const auto &overrides = view.GetFeatureOverrides();
    return view.IsTestFeatureEnabled() && !view.IsCanvasInterventionsEnabled() &&
            overrides.size() == 2 && overrides.at(RuntimeFeature::kTestFeature) &&
            !overrides.at(RuntimeFeature::kCanvasInterventions) ? 0 : 2;
}
