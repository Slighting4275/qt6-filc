#include "third_party/blink/public/mojom/context_menu/context_menu.mojom-blink.h"
#include "third_party/blink/public/mojom/context_menu/context_menu.mojom.h"
#include "third_party/blink/public/mojom/link_to_text/link_to_text.mojom.h"

#include <type_traits>

namespace ordinary = blink::mojom;
namespace renderer = blink::mojom::blink;

static_assert(std::is_same_v<decltype(ordinary::CustomContextMenuItem::submenu),
                            std::vector<ordinary::CustomContextMenuItemPtr>>);
static_assert(std::is_same_v<decltype(renderer::CustomContextMenuItem::submenu),
                            blink::Vector<renderer::CustomContextMenuItemPtr>>);
static_assert(std::is_same_v<decltype(ordinary::UntrustworthyContextMenuParams::link_url), GURL>);
static_assert(std::is_same_v<decltype(renderer::UntrustworthyContextMenuParams::form_control_type),
                            std::optional<renderer::FormControlType>>);

using Reply = base::OnceCallback<void(const std::string&, shared_highlighting::LinkGenerationError,
                                      shared_highlighting::LinkGenerationReadyStatus)>;
static_assert(std::is_same_v<ordinary::TextFragmentReceiver::RequestSelectorCallback, Reply>);

auto serializeMenu(blink::UntrustworthyContextMenuParams &menu)
{
    return ordinary::UntrustworthyContextMenuParams::Serialize(&menu);
}
