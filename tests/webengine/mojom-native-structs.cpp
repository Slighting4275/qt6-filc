#include "cc/mojom/overscroll_behavior.mojom-blink.h"
#include "cc/mojom/overscroll_behavior.mojom.h"

#include <type_traits>

static_assert(std::is_same_v<cc::mojom::OverscrollBehavior, mojo::native::NativeStruct>);
static_assert(std::is_same_v<cc::mojom::blink::OverscrollBehaviorPtr, mojo::native::NativeStructPtr>);
static_assert(std::is_same_v<cc::mojom::OverscrollBehaviorDataView, mojo::native::NativeStructDataView>);
static_assert(std::is_same_v<cc::mojom::internal::OverscrollBehavior_Data,
                            mojo::native::internal::NativeStruct_Data>);

using OverscrollSerializer = mojo::internal::Serializer<cc::mojom::OverscrollBehaviorDataView,
                                                        cc::OverscrollBehavior>;

void serializeOverscroll(cc::OverscrollBehavior &source,
                         mojo::internal::MessageFragment<cc::mojom::internal::OverscrollBehavior_Data> &fragment)
{
    OverscrollSerializer::Serialize(source, fragment);
}

bool deserializeOverscroll(cc::mojom::internal::OverscrollBehavior_Data *data,
                           cc::OverscrollBehavior &destination, mojo::Message &message)
{
    return OverscrollSerializer::Deserialize(data, &destination, &message);
}
