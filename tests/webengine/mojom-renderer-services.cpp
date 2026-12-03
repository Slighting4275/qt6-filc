#include "components/language_detection/content/common/language_detection.mojom-blink.h"
#include "components/language_detection/content/common/language_detection.mojom.h"
#include "components/network_hints/common/network_hints.mojom.h"
#include "components/spellcheck/common/spellcheck.mojom.h"
#include "components/visitedlink/common/visitedlink.mojom.h"
#include "components/web_cache/public/mojom/web_cache.mojom.h"

#include <type_traits>
#include <utility>

namespace language = language_detection::mojom;
namespace language_blink = language_detection::mojom::blink;

static_assert(language::LanguageDetectionModelStatus::kAfterDownload ==
              language_blink::LanguageDetectionModelStatus::kAfterDownload);
static_assert(std::is_same_v<language::ContentLanguageDetectionDriver::GetLanguageDetectionModelStatusCallback,
                            base::OnceCallback<void(language::LanguageDetectionModelStatus)>>);

void sendRendererServiceArguments(network_hints::mojom::NetworkHintsHandler &hints,
                                  visitedlink::mojom::VisitedLinkNotificationSink &visited,
                                  spellcheck::mojom::SpellCheckInitializationHost &spellcheck,
                                  web_cache::mojom::WebCache &cache,
                                  url::SchemeHostPort origin, base::ReadOnlySharedMemoryRegion history)
{
    hints.Preconnect(origin, false);
    visited.UpdateVisitedLinks(std::move(history));
    spellcheck.RequestDictionary();
    cache.ClearCache(true);
}
