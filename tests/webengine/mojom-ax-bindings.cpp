#ifdef QT_FILC_AX_TRACE_FIXTURE
#include "third_party/perfetto/include/perfetto/tracing/traced_value.h"

// The focused component test links the generated trace adapters with this sink.
void perfetto::TracedValue::WriteString(const std::string &) &&
{
}
#else
#include "ui/accessibility/ax_enums.mojom-blink.h"
#include "ui/accessibility/ax_enums.mojom.h"

#include <iostream>
#include <sstream>
#include <type_traits>

int main()
{
    using namespace ax::mojom;
    static_assert(std::is_same_v<Role, ax::mojom::blink::Role>);
    static_assert(std::is_same_v<HasPopup, ax::mojom::blink::HasPopup>);
    static_assert(static_cast<int32_t>(Role::kDefaultValue) == 181);
    static_assert(HasPopup::kNone == HasPopup::kFalse);

    if (!internal::Role_Data::kIsExtensible ||
        internal::HasPopup_Data::kIsExtensible ||
        ToKnownEnumValue(static_cast<Role>(-1)) != Role::kUnknown) {
        return 1;
    }
    std::ostringstream text;
    text << Role::kUnknown << ' ' << HasPopup::kNone;
    if (text.str() != "kUnknown {kFalse, kNone}")
        return 2;
    std::cout << "Accessibility enum values and component exports passed\n";
}
#endif
