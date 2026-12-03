#include "third_party/blink/public/mojom/gpu/gpu.mojom-blink.h"
#include "third_party/blink/public/mojom/quota/quota_manager_host.mojom.h"
#include "third_party/blink/public/mojom/script/script_evaluation_params.mojom.h"
#include "third_party/blink/public/mojom/storage_key/storage_key.mojom-blink.h"
#include "third_party/blink/public/mojom/storage_key/storage_key.mojom.h"

#include <type_traits>

namespace ordinary = blink::mojom;
namespace renderer = blink::mojom::blink;

static_assert(std::is_same_v<decltype(ordinary::StorageKey::top_level_site), net::SchemefulSite>);
static_assert(std::is_same_v<decltype(renderer::StorageKey::top_level_site), blink::BlinkSchemefulSite>);
static_assert(std::is_same_v<decltype(ordinary::StorageKey::nonce),
                            std::optional<base::UnguessableToken>>);
static_assert(static_cast<int>(ordinary::WantResultOption::kWantResultDateAndRegExpAllowed) == 2);

void readQuota(ordinary::QuotaManagerHost &host, ordinary::QuotaManagerHost::QueryStorageUsageAndQuotaCallback result)
{
    host.QueryStorageUsageAndQuota(std::move(result));
}

bool queryGpu(renderer::GpuDataManager &host, const blink::KURL &url, bool &blocked)
{
    return host.Are3DAPIsBlockedForUrl(url, &blocked);
}
