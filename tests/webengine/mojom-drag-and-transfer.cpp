#include "third_party/blink/public/mojom/drag/drag.mojom-blink.h"
#include "third_party/blink/public/mojom/drag/drag.mojom.h"

#include <type_traits>

namespace ordinary = blink::mojom;
namespace renderer = blink::mojom::blink;

static_assert(std::is_same_v<decltype(ordinary::DataTransferFile::file_system_access_token),
                            mojo::PendingRemote<ordinary::FileSystemAccessDataTransferToken>>);
static_assert(std::is_same_v<decltype(renderer::DataTransferFile::file_system_access_token),
                            mojo::PendingRemote<renderer::FileSystemAccessDataTransferToken>>);
static_assert(std::is_same_v<decltype(ordinary::DragData::items), std::vector<ordinary::DragItemPtr>>);
static_assert(std::is_same_v<decltype(renderer::DragData::items), blink::Vector<renderer::DragItemPtr>>);
static_assert(static_cast<int>(ui::mojom::DragOperation::kMove) == 16);

auto serializeDrag(blink::WebDragData &data)
{
    return renderer::DragData::SerializeAsMessage(&data);
}
