#include "alias.mojom-shared.h"
#include "components/attribution_reporting/debug_types.mojom-shared.h"
#include "components/attribution_reporting/source_type.mojom-features.h"
#include "components/attribution_reporting/source_type.mojom-params-data.h"
#include "components/attribution_reporting/source_type.mojom-send-validation.h"
#include "components/attribution_reporting/source_type.mojom-shared.h"
#include "third_party/perfetto/include/perfetto/tracing/traced_value.h"

#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>

#ifndef __FILC__
#error Build this test with Fil-C.
#endif

namespace {

int validation_errors = 0;
mojo::internal::ValidationError last_error = mojo::internal::VALIDATION_ERROR_NONE;

void require(bool condition, std::string_view message)
{
    if (!condition)
        throw std::runtime_error(std::string(message));
}

} // namespace

namespace mojo::internal {

void ReportValidationError(ValidationContext *, ValidationError error, const char *)
{
    ++validation_errors;
    last_error = error;
}

} // namespace mojo::internal

namespace perfetto {

// Supplies the trace writer symbol for the focused enum runtime executable.
void TracedValue::WriteString(const std::string &) &&
{
}

} // namespace perfetto

int main()
{
    using attribution_reporting::mojom::DebugDataType;
    using attribution_reporting::mojom::SourceType;
    using attribution_reporting::mojom::internal::DebugDataType_Data;
    using attribution_reporting::mojom::internal::SourceType_Data;
    using fixture::mojom::Alias;
    using fixture::mojom::internal::Alias_Data;
    using Serializer = mojo::internal::Serializer<SourceType, const SourceType>;

    static_assert(std::is_same_v<std::underlying_type_t<SourceType>, int32_t>);
    static_assert(SourceType::kMinValue == SourceType::kNavigation);
    static_assert(SourceType::kMaxValue == SourceType::kEvent);
    static_assert(!SourceType_Data::kIsExtensible);
    static_assert(!mojo::internal::HasSendValidationSerialize_v<SourceType, SourceType>);
    static_assert(Alias::kMinValue == Alias::kFirst && Alias::kMaxValue == Alias::kLast);

    try {
        require(IsKnownEnumValue(SourceType::kNavigation) &&
                IsKnownEnumValue(SourceType::kEvent) &&
                !IsKnownEnumValue(static_cast<SourceType>(2)),
                "SourceType must recognize its two original values");
        require(DebugDataType_Data::IsKnownValue(6) && DebugDataType_Data::IsKnownValue(8) &&
                !DebugDataType_Data::IsKnownValue(7) &&
                IsKnownEnumValue(DebugDataType::kTriggerNoMatchingFilterData),
                "The attribution enum must preserve its deprecated value gap");
        require(SourceType_Data::Validate(1, nullptr) && validation_errors == 0 &&
                !DebugDataType_Data::Validate(7, nullptr) && validation_errors == 1 &&
                last_error == mojo::internal::VALIDATION_ERROR_UNKNOWN_ENUM_VALUE,
                "Unknown enum values must report the Mojo validation error");

        int32_t wire_value = -1;
        Serializer::Serialize(SourceType::kEvent, &wire_value);
        SourceType deserialized = SourceType::kNavigation;
        require(wire_value == 1 && Serializer::Deserialize(wire_value, &deserialized) &&
                deserialized == SourceType::kEvent &&
                std::hash<SourceType>{}(deserialized) == std::hash<int32_t>{}(wire_value),
                "Mojo enum serialization and hashing must preserve the wire value");

        std::ostringstream values;
        values << SourceType::kEvent << ',' << static_cast<SourceType>(-3)
               << ',' << Alias::kSame;
        require(IsKnownEnumValue(Alias::kZero) && Alias_Data::IsKnownValue(-1) &&
                !Alias_Data::IsKnownValue(7) &&
                values.str() == "kEvent,Unknown SourceType value: -3,{kFirst, kSame}",
                "Enum printing must preserve known values, unknown values, and aliases");
        std::cout << "Mojom enum wire values, validation, hashing, and printing passed\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
