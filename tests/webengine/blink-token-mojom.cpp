#include "third_party/blink/public/mojom/tokens/tokens.mojom-blink.h"
#include "third_party/blink/public/mojom/tokens/tokens.mojom.h"

#include <type_traits>
#include <utility>

namespace {

namespace ordinary = blink::mojom;
namespace blink_ipc = blink::mojom::blink;

static_assert(std::is_same_v<decltype(ordinary::FrameToken::NewLocalFrameToken(
                                 std::declval<const blink::LocalFrameToken&>())), ordinary::FrameTokenPtr>);
static_assert(std::is_same_v<decltype(blink_ipc::FrameToken::NewRemoteFrameToken(
                                 std::declval<const blink::RemoteFrameToken&>())), blink_ipc::FrameTokenPtr>);

[[maybe_unused]] bool readToken(ordinary::internal::LocalFrameToken_Data* input,
                               blink::LocalFrameToken* output, mojo::Message* message)
{
    return mojo::internal::Deserialize<ordinary::LocalFrameTokenDataView>(input, output, message);
}

} // namespace
