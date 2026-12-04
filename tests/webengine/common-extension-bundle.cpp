#include "extensions/common/api/generated_schemas.h"

#include <initializer_list>
#include <string_view>

using Bundle = extensions::api::GeneratedSchemas;

int main()
{
    for (const std::string_view name : {"app.runtime", "app.window", "automation",
                                        "automationInternal", "declarativeNetRequest",
                                        "fileSystem", "hid", "iconVariants", "networkingPrivate",
                                        "printerProvider", "printerProviderInternal",
                                        "virtualKeyboard", "webRequestInternal", "webViewRequest"}) {
        const auto schema = Bundle::Get(name);
        if (!Bundle::IsGenerated(name) || schema.empty())
            return 1;
    }
    if (Bundle::IsGenerated("unknown") || !Bundle::Get("unknown").empty())
        return 2;

    const auto fileSystem = Bundle::Get("fileSystem");
    if (!fileSystem.contains("\"optional\":true,\"type\":\"array\",\"items\":{\"isInstanceOf\":\"FileEntry\"") ||
        !fileSystem.contains("\"returns\":{\"name\":\"retainEntry\",\"type\":\"string\"}") ||
        !Bundle::Get("hid").contains("\"deprecated\":\"Equivalent to setting $(ref:DeviceFilter.vendorId).\"") ||
        !Bundle::Get("networkingPrivate").contains("\"deprecated\":\"Use getNetworks.\""))
        return 3;

    const auto request = Bundle::Get("declarativeNetRequest");
    if (!request.contains("\"$ref\":\"extensionTypes.FrameType\"") ||
        !request.contains("\"DYNAMIC_RULESET_ID\":{\"value\":\"_dynamic\",\"type\":\"string\"}") ||
        !request.contains("\"MAX_NUMBER_OF_DYNAMIC_RULES\":{\"value\":30000,\"type\":\"integer\"}"))
        return 4;

    const auto printers = Bundle::Get("printerProvider");
    if (!printers.contains("\"name\":\"onGetUsbPrinterInfoRequested\"") ||
        !printers.contains("\"$ref\":\"usb.Device\"") ||
        !printers.contains("\"name\":\"resultCallback\",\"parameters\":[{\"name\":\"printerInfo\","
                           "\"optional\":true,\"$ref\":\"printerProvider.PrinterInfo\"}],\"type\":\"function\""))
        return 5;

    if (!Bundle::Get("app.runtime").contains("\"isInstanceOf\":\"Entry\"") ||
        !Bundle::Get("app.window").contains("\"frame\":{\"choices\":[{\"type\":\"string\"},"
                                            "{\"$ref\":\"app.window.FrameOptions\"}],\"optional\":true}"))
        return 6;

    const auto automation = Bundle::Get("automation");
    if (!automation.contains("\"id\":\"automation.AutomationNode\"") ||
        !automation.contains("\"$ref\":\"automation.AutomationNode\"") ||
        !automation.contains("\"name\":\"getDesktop\""))
        return 7;
}
