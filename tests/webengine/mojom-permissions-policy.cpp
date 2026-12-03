#include "services/network/public/mojom/content_security_policy.mojom-blink.h"
#include "services/network/public/mojom/content_security_policy.mojom.h"
#include "services/network/public/mojom/permissions_policy/permissions_policy.mojom-blink.h"
#include "services/network/public/mojom/permissions_policy/permissions_policy.mojom.h"

#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

namespace ordinary = network::mojom;
namespace blink_ipc = network::mojom::blink;

using Algorithm = ordinary::IntegrityAlgorithm;
static_assert(std::is_same_v<Algorithm, blink_ipc::IntegrityAlgorithm>);
static_assert(std::is_same_v<decltype(ordinary::CSPSourceList::report_hash_algorithm),
                            std::optional<Algorithm>>);
static_assert(std::is_same_v<decltype(blink_ipc::CSPSourceList::report_hash_algorithm),
                            std::optional<Algorithm>>);
static_assert(std::is_same_v<decltype(ordinary::CSPSourceList::hashes),
                            std::vector<network::IntegrityMetadata>>);
static_assert(std::is_same_v<decltype(blink_ipc::CSPSourceList::hashes),
                            blink::Vector<network::IntegrityMetadata>>);
static_assert(std::is_same_v<ordinary::PermissionsPolicyFeature, blink_ipc::PermissionsPolicyFeature>);
static_assert(static_cast<int>(ordinary::PermissionsPolicyFeature::kCamera) == 2);
static_assert(static_cast<int>(ordinary::PermissionsPolicyFeature::kSyncXHR) == 13);
static_assert(!std::is_default_constructible_v<network::PermissionsPolicy>);
static_assert(std::is_constructible_v<network::PermissionsPolicy, mojo::DefaultConstruct::Tag>);

bool readReportHash(ordinary::CSPSourceListDataView input, std::optional<Algorithm> &output)
{
    return input.ReadReportHashAlgorithm(&output);
}
