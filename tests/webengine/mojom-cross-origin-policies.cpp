#include "services/network/public/mojom/cross_origin_embedder_policy.mojom-blink.h"
#include "services/network/public/mojom/cross_origin_embedder_policy.mojom.h"
#include "services/network/public/mojom/cross_origin_opener_policy.mojom-blink.h"
#include "services/network/public/mojom/cross_origin_opener_policy.mojom.h"
#include "services/network/public/mojom/document_isolation_policy.mojom-blink.h"
#include "services/network/public/mojom/document_isolation_policy.mojom.h"

#include <optional>
#include <string>
#include <type_traits>
#include <utility>

namespace ordinary = network::mojom;
namespace blink_ipc = network::mojom::blink;

static_assert(static_cast<int>(ordinary::CrossOriginOpenerPolicyValue::kUnsafeNone) == 0);
static_assert(static_cast<int>(ordinary::CrossOriginOpenerPolicyValue::kSameOriginPlusCoep) == 3);
static_assert(std::is_same_v<ordinary::CoopAccessReportType, blink_ipc::CoopAccessReportType>);
static_assert(std::is_same_v<ordinary::RequestDestination, blink_ipc::RequestDestination>);
static_assert(std::is_same_v<decltype(ordinary::CrossOriginOpenerPolicy::reporting_endpoint),
                            std::optional<std::string>>);
static_assert(std::is_same_v<decltype(blink_ipc::CrossOriginOpenerPolicy::reporting_endpoint),
                            blink::String>);
static_assert(std::is_same_v<decltype(ordinary::CrossOriginOpenerPolicyReporterParams::reporter),
                            mojo::PendingRemote<ordinary::CrossOriginOpenerPolicyReporter>>);
static_assert(std::is_same_v<decltype(blink_ipc::CrossOriginOpenerPolicyReporterParams::reporter),
                            mojo::PendingRemote<blink_ipc::CrossOriginOpenerPolicyReporter>>);

void cloneReporter(blink_ipc::DocumentIsolationPolicyReporter &reporter,
                   mojo::PendingReceiver<blink_ipc::DocumentIsolationPolicyReporter> receiver)
{
    reporter.Clone(std::move(receiver));
}
