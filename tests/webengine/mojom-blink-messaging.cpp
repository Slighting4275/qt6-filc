#include "third_party/blink/public/mojom/messaging/transferable_message.mojom-blink.h"
#include "third_party/blink/public/mojom/messaging/transferable_message.mojom.h"
#include "third_party/blink/renderer/bindings/core/v8/v8_image_bitmap_options.h"

#include <type_traits>
#include <utility>

namespace ordinary = blink::mojom;
namespace renderer = blink::mojom::blink;

static_assert(std::is_same_v<decltype(ordinary::TransferableMessage::message),
                            blink::CloneableMessage>);
static_assert(std::is_same_v<decltype(renderer::TransferableMessage::message),
                            blink::BlinkCloneableMessage>);
static_assert(std::is_same_v<decltype(renderer::TransferableMessage::array_buffer_contents_array),
                            blink::Vector<blink::ArrayBufferContents>>);
static_assert(std::is_same_v<decltype(renderer::TransferableMessage::ports),
                            blink::Vector<blink::MessagePortDescriptor>>);
static_assert(std::is_same_v<decltype(ordinary::CloneableMessage::file_system_access_tokens),
                            std::vector<mojo::PendingRemote<ordinary::FileSystemAccessTransferToken>>>);
static_assert(std::is_same_v<decltype(renderer::CloneableMessage::file_system_access_tokens),
                            blink::Vector<mojo::PendingRemote<renderer::FileSystemAccessTransferToken>>>);

static_assert(std::is_same_v<decltype(std::declval<blink::ImageBitmapOptions>().resizeWidth()), uint32_t>);
static_assert(std::is_same_v<decltype(std::declval<blink::ImageBitmapOptions>().imageOrientation()),
                            blink::V8ImageOrientation>);

void setBitmapOptions(blink::ImageBitmapOptions &options)
{
    options.setImageOrientation(blink::V8ImageOrientation::Enum::kFlipY);
    options.setResizeWidth(64);
}

bool roundTripMessagePort(blink::MessagePortDescriptor &sender, blink::MessagePortDescriptor &receiver)
{
    auto message = ordinary::MessagePortDescriptor::SerializeAsMessage(&sender);
    return renderer::MessagePortDescriptor::DeserializeFromMessage(std::move(message), &receiver);
}
