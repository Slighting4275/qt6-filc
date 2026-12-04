#include "chrome/common/extensions/api/generated_schemas.h"

#include <initializer_list>
#include <string_view>

using Bundle = extensions::api::ChromeGeneratedSchemas;

int main()
{
    for (const std::string_view name : {"app", "commands", "declarativeContent", "dom",
                                       "enterprise.hardwarePlatform", "inputMethodPrivate",
                                       "privacy", "proxy", "tts", "ttsEngine", "webrtcLoggingPrivate"}) {
        if (!Bundle::IsGenerated(name) || Bundle::Get(name).empty())
            return 1;
    }
    const auto logging = Bundle::Get("webrtcLoggingPrivate");
    if (!logging.contains("\"name\":\"getLogsDirectory\"") ||
        !logging.contains("\"isInstanceOf\":\"DirectoryEntry\"") ||
        !logging.contains("\"does_not_support_promises\":\"Custom hook sets lastError crbug.com/1504349\"") ||
        !logging.contains("\"$ref\":\"webrtcLoggingPrivate.RequestInfo\"")) {
        return 2;
    }
    const auto hardware = Bundle::Get("enterprise.hardwarePlatform");
    if (!hardware.contains("\"id\":\"enterprise.hardwarePlatform.HardwarePlatformInfo\"") ||
        !hardware.contains("\"name\":\"getHardwarePlatformInfo\"") ||
        Bundle::IsGenerated("unknown")) {
        return 3;
    }
}
