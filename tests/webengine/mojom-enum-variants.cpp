#include <cstdint>
#include <iostream>
#include <type_traits>

#include "components/attribution_reporting/source_type.mojom-blink-forward.h"
#include "components/attribution_reporting/source_type.mojom-forward.h"

static_assert(std::is_same_v<attribution_reporting::mojom::blink::SourceType,
                             attribution_reporting::mojom::SourceType>);

#include "components/attribution_reporting/debug_types.mojom-blink.h"
#include "components/attribution_reporting/debug_types.mojom.h"
#include "components/attribution_reporting/os_registration_error.mojom-blink.h"
#include "components/attribution_reporting/os_registration_error.mojom.h"
#include "components/attribution_reporting/registration_eligibility.mojom-blink.h"
#include "components/attribution_reporting/registration_eligibility.mojom.h"
#include "components/attribution_reporting/source_registration_error.mojom-blink.h"
#include "components/attribution_reporting/source_registration_error.mojom.h"
#include "components/attribution_reporting/source_registration_time_config.mojom-blink.h"
#include "components/attribution_reporting/source_registration_time_config.mojom.h"
#include "components/attribution_reporting/source_type.mojom-blink-import-headers.h"
#include "components/attribution_reporting/source_type.mojom-blink-test-utils.h"
#include "components/attribution_reporting/source_type.mojom-blink.h"
#include "components/attribution_reporting/source_type.mojom-import-headers.h"
#include "components/attribution_reporting/source_type.mojom-shared-message-ids.h"
#include "components/attribution_reporting/source_type.mojom-test-utils.h"
#include "components/attribution_reporting/source_type.mojom.h"
#include "components/attribution_reporting/trigger_data_matching.mojom-blink.h"
#include "components/attribution_reporting/trigger_data_matching.mojom.h"
#include "components/attribution_reporting/trigger_registration_error.mojom-blink.h"
#include "components/attribution_reporting/trigger_registration_error.mojom.h"

#ifndef __FILC__
#error Build this test with Fil-C.
#endif

namespace standard = attribution_reporting::mojom;
namespace blink_mojom = attribution_reporting::mojom::blink;
namespace messages = attribution_reporting::mojom::messages;

static_assert(std::is_same_v<standard::DebugDataType, blink_mojom::DebugDataType>);
static_assert(std::is_same_v<standard::OsRegistrationError, blink_mojom::OsRegistrationError>);
static_assert(std::is_same_v<standard::RegistrationEligibility, blink_mojom::RegistrationEligibility>);
static_assert(std::is_same_v<standard::SourceRegistrationError, blink_mojom::SourceRegistrationError>);
static_assert(std::is_same_v<standard::SourceRegistrationTimeConfig, blink_mojom::SourceRegistrationTimeConfig>);
static_assert(std::is_same_v<standard::TriggerDataMatching, blink_mojom::TriggerDataMatching>);
static_assert(std::is_same_v<standard::TriggerRegistrationError, blink_mojom::TriggerRegistrationError>);

int main()
{
    const auto source = blink_mojom::SourceType::kEvent;
    if (!standard::IsKnownEnumValue(source) || static_cast<int32_t>(source) != 1)
        return 1;
    std::cout << "The ordinary and Blink C++ bindings share all eight enum types and wire values\n";
}
