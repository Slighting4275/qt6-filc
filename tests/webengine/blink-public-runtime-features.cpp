#include "third_party/blink/public/common/features_generated.h"
#include "third_party/blink/public/platform/web_runtime_features_base.h"
#include "third_party/blink/public/web/web_origin_trials.h"

#include <type_traits>

using Runtime = blink::WebRuntimeFeaturesBase;
using OriginTrials = blink::WebOriginTrials;
using DocumentQuery = bool (*)(const blink::WebDocument *);
using ContextQuery = bool (*)(v8::Local<v8::Context>);

static_assert(std::is_same_v<decltype(blink::features::kAccelerated2dCanvas), const base::Feature>);
static_assert(std::is_same_v<decltype(&Runtime::EnableSharedArrayBuffer), void (*)(bool)>);
static_assert(std::is_same_v<decltype(&Runtime::IsSharedArrayBufferEnabled), bool (*)()>);
static_assert(std::is_same_v<decltype(&Runtime::IsOriginTrialsSampleAPIEnabledByRuntimeFlag),
                             bool (*)()>);
static_assert(std::is_same_v<decltype(static_cast<DocumentQuery>(
                                     &OriginTrials::IsOriginTrialsSampleAPIEnabled)),
                             DocumentQuery>);
static_assert(std::is_same_v<decltype(static_cast<ContextQuery>(
                                     &OriginTrials::IsOriginTrialsSampleAPIEnabled)),
                             ContextQuery>);
