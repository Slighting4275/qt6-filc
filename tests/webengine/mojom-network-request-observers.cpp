#include "services/network/public/cpp/ad_auction/event_record.h"
#include "services/network/public/mojom/devtools_observer.mojom-blink.h"
#include "services/network/public/mojom/devtools_observer.mojom.h"
#include "services/network/public/mojom/url_loader_network_service_observer.mojom-blink.h"
#include "services/network/public/mojom/url_loader_network_service_observer.mojom.h"

#include <optional>
#include <type_traits>

namespace ordinary = network::mojom;
namespace renderer = network::mojom::blink;

using OrdinaryObserver = ordinary::URLLoaderNetworkServiceObserver;
using RendererObserver = renderer::URLLoaderNetworkServiceObserver;

static_assert(std::is_same_v<decltype(ordinary::URLResponseHeadDevToolsInfo::response_time),
                            base::Time>);
static_assert(std::is_same_v<decltype(renderer::URLResponseHeadDevToolsInfo::response_time),
                            base::Time>);

static_assert(std::is_invocable_v<decltype(&OrdinaryObserver::OnAdAuctionEventRecordHeaderReceived),
                                  OrdinaryObserver &, network::AdAuctionEventRecord,
                                  std::optional<url::Origin>>);
static_assert(std::is_invocable_v<decltype(&RendererObserver::OnAdAuctionEventRecordHeaderReceived),
                                  RendererObserver &, renderer::AdAuctionEventRecordPtr,
                                  scoped_refptr<const blink::SecurityOrigin>>);

static_assert(std::is_invocable_v<decltype(&OrdinaryObserver::Clone), OrdinaryObserver &,
                                  mojo::PendingReceiver<OrdinaryObserver>>);
static_assert(std::is_invocable_v<decltype(&RendererObserver::Clone), RendererObserver &,
                                  mojo::PendingReceiver<RendererObserver>>);
