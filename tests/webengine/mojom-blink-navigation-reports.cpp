#include "third_party/blink/public/mojom/loader/code_cache.mojom-blink.h"
#include "third_party/blink/public/mojom/loader/code_cache.mojom-shared-message-ids.h"
#include "third_party/blink/public/mojom/loader/pause_subresource_loading_handle.mojom-blink.h"
#include "third_party/blink/public/mojom/loader/same_document_navigation_type.mojom-shared.h"
#include "third_party/blink/public/mojom/reporting/reporting.mojom-blink.h"
#include "third_party/blink/public/mojom/reporting/reporting.mojom-shared-message-ids.h"
#include "third_party/blink/public/mojom/reporting/reporting.mojom.h"

#include <cstdint>
#include <optional>
#include <string>
#include <utility>

using Navigation = blink::mojom::SameDocumentNavigationType;
static_assert(static_cast<int>(Navigation::kFragment) == 0);
static_assert(static_cast<int>(Navigation::kHistoryApi) == 1);
static_assert(static_cast<int>(Navigation::kNavigationApiIntercept) == 2);
static_assert(static_cast<int>(Navigation::kPrerenderNoVarySearchActivation) == 3);

using PauseHandle = blink::mojom::blink::PauseSubresourceLoadingHandle;
static_assert(requires { typename PauseHandle::Proxy_; });

using CacheMessage = blink::mojom::messages::CodeCacheHost;
using ReportMessage = blink::mojom::messages::ReportingServiceProxy;
static_assert(static_cast<std::uint32_t>(CacheMessage::kFetchCachedCode) == 1);
static_assert(static_cast<std::uint32_t>(ReportMessage::kQueueInterventionReport) == 0);
static_assert(static_cast<std::uint32_t>(ReportMessage::kQueueCSPHashReport) == 7);

using Cache = blink::mojom::blink::CodeCacheHost;
static_assert(requires(Cache& cache, const blink::KURL& url, Cache::FetchCachedCodeCallback callback) {
    cache.FetchCachedCode(blink::mojom::blink::CodeCacheType::kJavascript, url, std::move(callback));
});

static_assert(requires(blink::mojom::ReportingServiceProxy& proxy,
                       const GURL& url, const std::string& message, std::optional<base::Time> removal) {
    proxy.QueueDeprecationReport(url, message, removal, message, std::nullopt, 7, 11);
});

static_assert(requires(blink::mojom::blink::ReportingServiceProxy& proxy, const blink::KURL& url,
                       const blink::String& text, std::optional<base::Time> removal) {
    proxy.QueueDeprecationReport(url, text, removal, text, text, 7, 11);
    proxy.QueueCspViolationReport(url, text, text, text, text, text, text, text, text, text,
                                  std::uint16_t{200}, 7, 11);
});
