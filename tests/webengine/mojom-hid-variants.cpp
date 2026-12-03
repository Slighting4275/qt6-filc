#include "mojo/public/cpp/bindings/remote.h"
#include "services/device/public/mojom/hid.mojom-blink.h"
#include "services/device/public/mojom/hid.mojom.h"

#include <type_traits>
#include <vector>

using Manager = device::mojom::HidManager;
using BlinkManager = device::mojom::blink::HidManager;
using Collection = device::mojom::HidCollectionInfo;
using BlinkCollection = device::mojom::blink::HidCollectionInfo;
using Client = device::mojom::HidConnectionClient;
using Watcher = device::mojom::HidConnectionWatcher;

static_assert(Manager::Version_ == 2 && BlinkManager::Version_ == 2);
static_assert(Manager::PassesAssociatedKinds_ && BlinkManager::PassesAssociatedKinds_);
static_assert(!device::mojom::HidConnectionClient::PassesAssociatedKinds_);
static_assert(device::mojom::HidManagerClient::kDeviceChangedMinVersion == 2);
static_assert(Manager::Uuid_ == base::Token(0x9e93176542c94afdULL, 0x9dc59086621b7bb6ULL));
static_assert(std::is_same_v<decltype(Collection::children),
                             std::vector<device::mojom::HidCollectionInfoPtr>>);
static_assert(std::is_same_v<decltype(BlinkCollection::children),
                             blink::Vector<device::mojom::blink::HidCollectionInfoPtr>>);

void enumerateHid(mojo::Remote<Manager> &manager,
                  mojo::PendingAssociatedRemote<device::mojom::HidManagerClient> client,
                  Manager::GetDevicesAndSetClientCallback callback)
{
    manager->GetDevicesAndSetClient(std::move(client), std::move(callback));
}

void connectHid(mojo::Remote<Manager> &manager, const std::string &guid,
                mojo::PendingRemote<Client> client, mojo::PendingRemote<Watcher> watcher,
                Manager::ConnectCallback callback)
{
    manager->Connect(guid, std::move(client), std::move(watcher),
                     false, false, std::move(callback));
}
