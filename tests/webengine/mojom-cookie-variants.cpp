#include "services/network/public/mojom/cookie_manager.mojom-blink.h"
#include "services/network/public/mojom/cookie_manager.mojom.h"
#include "services/network/public/mojom/cookie_partition_key.mojom.h"
#include "services/network/public/mojom/restricted_cookie_manager.mojom-blink.h"
#include "services/network/public/mojom/restricted_cookie_manager.mojom.h"

#include <type_traits>
#include <utility>
#include <vector>

namespace {

namespace ordinary = network::mojom;
namespace blink_mojom = network::mojom::blink;

using OrdinaryManager = ordinary::RestrictedCookieManager;
using BlinkManager = blink_mojom::RestrictedCookieManager;

using OrdinaryListenerMethod = void (OrdinaryManager::*)(
    const GURL&, const net::SiteForCookies&, const url::Origin&, net::StorageAccessApiStatus,
    mojo::PendingRemote<ordinary::CookieChangeListener>, OrdinaryManager::AddChangeListenerCallback);
using BlinkListenerMethod = void (BlinkManager::*)(
    const blink::KURL&, const net::SiteForCookies&, const scoped_refptr<const blink::SecurityOrigin>&,
    net::StorageAccessApiStatus, mojo::PendingRemote<blink_mojom::CookieChangeListener>,
    BlinkManager::AddChangeListenerCallback);

static_assert(std::is_same_v<decltype(&OrdinaryManager::AddChangeListener), OrdinaryListenerMethod>);
static_assert(std::is_same_v<decltype(&BlinkManager::AddChangeListener), BlinkListenerMethod>);

using OrdinaryResponseTraits = mojo::StructTraits<ordinary::CookiesResponseDataView, ordinary::CookiesResponsePtr>;
using BlinkResponseTraits = mojo::StructTraits<ordinary::CookiesResponseDataView, blink_mojom::CookiesResponsePtr>;
static_assert(std::is_same_v<decltype(OrdinaryResponseTraits::version_buffer(
                                 std::declval<ordinary::CookiesResponsePtr&>())), base::ReadOnlySharedMemoryRegion&>);
static_assert(std::is_same_v<decltype(BlinkResponseTraits::version_buffer(
                                 std::declval<blink_mojom::CookiesResponsePtr&>())), base::ReadOnlySharedMemoryRegion&>);

static_assert(!std::is_default_constructible_v<net::CookiePartitionKey>);
static_assert(std::is_same_v<decltype(ordinary::CookiePartitionKeyCollection::keys),
                             std::vector<net::CookiePartitionKey>>);
static_assert(std::is_same_v<decltype(ordinary::CookieOrLine::NewCookie(std::declval<const net::CanonicalCookie&>())),
                             ordinary::CookieOrLinePtr>);
static_assert(std::is_same_v<decltype(blink_mojom::CookieOrLine::NewCookieString(std::declval<const blink::String&>())),
                             blink_mojom::CookieOrLinePtr>);

} // namespace
