#include "components/os_crypt/async/common/encryptor.mojom.h"
#include "components/services/storage/public/mojom/filesystem/directory.mojom-blink.h"
#include "components/services/storage/public/mojom/filesystem/directory.mojom.h"
#include "ui/events/mojom/event_latency_metadata.mojom-blink.h"
#include "ui/events/mojom/event_latency_metadata.mojom.h"

#include <concepts>
#include <map>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

using EncryptorTraits = mojo::StructTraits<os_crypt_async::mojom::EncryptorDataView,
                                           os_crypt_async::Encryptor>;
using KeyEntries = std::map<std::string, std::optional<os_crypt_async::Encryptor::Key>>;

static_assert(std::is_same_v<decltype(EncryptorTraits::key_entries(
                                 std::declval<const os_crypt_async::Encryptor&>())),
                             const KeyEntries&>);

static_assert(requires(storage::mojom::Directory& directory,
                       const base::FilePath& path, base::File::Error* error,
                       std::vector<base::FilePath>* entries) {
    { directory.GetEntries(path, storage::mojom::GetEntriesMode::kFilesOnly, error, entries) }
        -> std::same_as<bool>;
});

static_assert(requires(ui::mojom::EventLatencyMetadataDataView view, base::TimeTicks* time) {
    { view.ReadArrivedInBrowserMainTimestamp(time) } -> std::same_as<bool>;
    { view.ReadDispatchedToRenderer(time) } -> std::same_as<bool>;
});
