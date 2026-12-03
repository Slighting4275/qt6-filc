#include "third_party/blink/public/mojom/file_system_access/file_system_access_data_transfer_token.mojom-blink.h"
#include "third_party/blink/public/mojom/file_system_access/file_system_access_transfer_token.mojom.h"

#include <type_traits>
#include <utility>

using FileSystemToken = blink::mojom::FileSystemAccessTransferToken;
using FileSystemDataToken = blink::mojom::blink::FileSystemAccessDataTransferToken;

static_assert(std::is_invocable_v<decltype(&FileSystemToken::Clone), FileSystemToken &,
                                  mojo::PendingReceiver<FileSystemToken>>);
static_assert(std::is_invocable_v<decltype(&FileSystemDataToken::Clone), FileSystemDataToken &,
                                  mojo::PendingReceiver<FileSystemDataToken>>);
template <typename Callback>
concept TokenCallback = requires(Callback callback, const base::UnguessableToken &id) {
    std::move(callback).Run(id);
};

static_assert(TokenCallback<FileSystemToken::GetInternalIDCallback>);
static_assert(TokenCallback<FileSystemDataToken::GetInternalIdCallback>);
