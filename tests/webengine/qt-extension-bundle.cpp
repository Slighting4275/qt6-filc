#include "qtwebengine/common/extensions/api/generated_schemas.h"

#include <initializer_list>
#include <string_view>

using Bundle = extensions::api::QtWebEngineGeneratedSchemas;

int main()
{
    for (const std::string_view name : {"pdfViewerPrivate", "resourcesPrivate",
                                       "tabs", "webrtcDesktopCapturePrivate"}) {
        const auto schema = Bundle::Get(name);
        if (!Bundle::IsGenerated(name) || schema.empty() || schema.contains("\"description\":"))
            return 1;
    }
    if (Bundle::IsGenerated("unknown") || !Bundle::Get("unknown").empty())
        return 2;

    const auto tabs = Bundle::Get("tabs");
    if (!tabs.contains("\"id\":\"tabs.Tab\"") ||
        !tabs.contains("\"$ref\":\"tabs.Tab\",\"optional\":true") ||
        !tabs.contains("\"TAB_ID_NONE\":{\"value\":-1}")) {
        return 3;
    }
    const auto resources = Bundle::Get("resourcesPrivate");
    if (!resources.contains("\"type\":\"function\"") ||
        !resources.contains("\"$ref\":\"resourcesPrivate.Component\"") ||
        !resources.contains("\"additionalProperties\":{\"type\":\"any\"}")) {
        return 4;
    }
    const auto capture = Bundle::Get("webrtcDesktopCapturePrivate");
    if (!capture.contains("\"does_not_support_promises\":\"Synchronous return and callback crbug.com/1143032\"") ||
        !capture.contains("\"returns\":{\"name\":\"chooseDesktopMedia\",\"type\":\"integer\"}") ||
        !capture.contains("\"$ref\":\"webrtcDesktopCapturePrivate.Options\"")) {
        return 5;
    }
}
