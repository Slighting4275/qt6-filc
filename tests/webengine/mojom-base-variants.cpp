#include "mojo/public/mojom/base/generic_pending_associated_receiver.mojom-blink.h"
#include "mojo/public/mojom/base/generic_pending_associated_receiver.mojom.h"
#include "mojo/public/mojom/base/time.mojom-blink.h"
#include "mojo/public/mojom/base/unguessable_token.mojom.h"

#include <type_traits>
#include <utility>

namespace {

namespace ordinary = mojo_base::mojom;
namespace blink_ipc = mojo_base::mojom::blink;

using OrdinaryEndpoint = mojo::PendingAssociatedReceiver<ordinary::GenericAssociatedInterface>;
using BlinkEndpoint = mojo::PendingAssociatedReceiver<blink_ipc::GenericAssociatedInterface>;

static_assert(std::is_same_v<decltype(ordinary::GenericPendingAssociatedReceiver::receiver), OrdinaryEndpoint>);
static_assert(std::is_same_v<decltype(blink_ipc::GenericPendingAssociatedReceiver::receiver), BlinkEndpoint>);

using Traits = mojo::StructTraits<ordinary::GenericPendingAssociatedReceiverDataView,
                                 ordinary::GenericPendingAssociatedReceiverPtr>;
static_assert(std::is_same_v<decltype(Traits::receiver(std::declval<ordinary::GenericPendingAssociatedReceiverPtr&>())),
                             OrdinaryEndpoint&>);

static_assert(std::is_same_v<decltype(blink_ipc::TimeTicks::New(int64_t{})), blink_ipc::TimeTicksPtr>);
static_assert(std::is_same_v<decltype(ordinary::UnguessableToken::New(uint64_t{}, uint64_t{})),
                             ordinary::UnguessableTokenPtr>);

} // namespace
