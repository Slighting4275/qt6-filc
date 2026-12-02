#include "ui/base/mojom/dialog_button.mojom-blink.h"
#include "ui/base/mojom/dialog_button.mojom.h"
#include "ui/base/mojom/menu_source_type.mojom-blink.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/base/mojom/window_show_state.mojom-blink.h"
#include "ui/base/mojom/window_show_state.mojom.h"

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>

#ifndef __FILC__
#error Build this test with Fil-C.
#endif

namespace {

int validation_errors = 0;

void require(bool condition, std::string_view message)
{
    if (!condition)
        throw std::runtime_error(std::string(message));
}

} // namespace

namespace mojo::internal {

void ReportValidationError(ValidationContext *, ValidationError error, const char *)
{
    require(error == VALIDATION_ERROR_UNKNOWN_ENUM_VALUE, "Unexpected Mojo validation error");
    ++validation_errors;
}

} // namespace mojo::internal

int main()
{
    using ui::mojom::DialogButton;
    using ui::mojom::MenuSourceType;
    using ui::mojom::WindowShowState;
    using ui::mojom::internal::DialogButton_Data;
    using ui::mojom::internal::MenuSourceType_Data;
    using ui::mojom::internal::WindowShowState_Data;
    using Serializer = mojo::internal::Serializer<WindowShowState, WindowShowState>;
    static_assert(std::is_same_v<DialogButton, ui::mojom::blink::DialogButton>);
    static_assert(std::is_same_v<MenuSourceType, ui::mojom::blink::MenuSourceType>);
    static_assert(std::is_same_v<WindowShowState, ui::mojom::blink::WindowShowState>);
    static_assert(!DialogButton_Data::kIsExtensible);
    static_assert(MenuSourceType_Data::kIsExtensible && WindowShowState_Data::kIsExtensible);
    static_assert(MenuSourceType::kDefaultValue == MenuSourceType::kNone);
    static_assert(WindowShowState::kDefaultValue == WindowShowState::kDefault);

    try {
        constexpr int32_t unknown = 12345;
        require(!DialogButton_Data::Validate(unknown, nullptr) && validation_errors == 1,
                "The closed dialog enum must report an unknown wire value");
        require(WindowShowState_Data::Validate(unknown, nullptr) &&
                MenuSourceType_Data::Validate(unknown, nullptr) && validation_errors == 1,
                "Extensible enums must accept an unknown wire value");
        require(!IsKnownEnumValue(static_cast<WindowShowState>(unknown)) &&
                ToKnownEnumValue(static_cast<WindowShowState>(unknown)) == WindowShowState::kDefault &&
                ToKnownEnumValue(MenuSourceType::kKeyboard) == MenuSourceType::kKeyboard,
                "Mapping to a known enum value must preserve a recognized value or use the declared default");
        WindowShowState value = WindowShowState::kNormal;
        require(Serializer::Deserialize(unknown, &value) && value == WindowShowState::kDefault &&
                Serializer::Deserialize(6, &value) && value == WindowShowState::kEnd,
                "The serializer must preserve the later enumerator and map an unknown value to the default");
        int32_t wire = -1;
        Serializer::Serialize(value, &wire);
        require(wire == 6, "The later enumerator must retain its wire value");
        std::cout << "Mojom UI enums preserve extensibility, defaults, and versioned wire values\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
