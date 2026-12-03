#include "third_party/blink/public/mojom/origin_trials/origin_trial_state_host.mojom-blink.h"
#include "third_party/blink/public/mojom/origin_trials/origin_trial_state_host.mojom.h"

#include <type_traits>

namespace trial = blink::mojom;
namespace renderer = blink::mojom::blink;

using BrowserUpdates = base::flat_map<trial::RuntimeFeature, trial::OriginTrialFeatureStatePtr>;
using RendererUpdates = blink::HashMap<renderer::RuntimeFeature, renderer::OriginTrialFeatureStatePtr>;
using RendererOrigins = blink::Vector<scoped_refptr<const blink::SecurityOrigin>>;

static_assert(std::is_same_v<decltype(&trial::OriginTrialStateHost::ApplyFeatureDiffForOriginTrial),
        void (trial::OriginTrialStateHost::*)(BrowserUpdates)>);
static_assert(std::is_same_v<decltype(&renderer::OriginTrialStateHost::ApplyFeatureDiffForOriginTrial),
        void (renderer::OriginTrialStateHost::*)(RendererUpdates)>);
static_assert(std::is_same_v<decltype(&trial::OriginTrialStateHost::EnablePersistentTrial),
        void (trial::OriginTrialStateHost::*)(const std::string &, const std::vector<url::Origin> &)>);
static_assert(std::is_same_v<decltype(&renderer::OriginTrialStateHost::EnablePersistentTrial),
        void (renderer::OriginTrialStateHost::*)(const blink::String &, const RendererOrigins &)>);

void sendRendererTrialUpdate(renderer::OriginTrialStateHost &host, const blink::String &token)
{
    RendererUpdates updates;
    auto state = renderer::OriginTrialFeatureState::New(true, blink::Vector<blink::String>{token});
    updates.insert(renderer::RuntimeFeature::kTestFeature, std::move(state));
    host.ApplyFeatureDiffForOriginTrial(std::move(updates));
}
