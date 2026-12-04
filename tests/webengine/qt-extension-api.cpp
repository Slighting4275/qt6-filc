#include "qtwebengine/common/extensions/api/resources_private.h"
#include "qtwebengine/common/extensions/api/tabs.h"
#include "qtwebengine/common/extensions/api/webrtc_desktop_capture_private.h"

namespace resources = extensions::api::resources_private::GetStrings;
namespace capture = extensions::api::webrtc_desktop_capture_private;
namespace choose = capture::ChooseDesktopMedia;
namespace tabs = extensions::api::tabs;

int main()
{
    base::Value::Dict translations;
    translations.Set("language", "en");
    translations.Set("strings", base::Value::Dict().Set("save", "Save"));
    const auto result = resources::Results::Result::FromValue(translations);
    if (!result || result->additional_properties != translations)
        return 1;
    const auto response = resources::Results::Create(*result);
    if (response.size() != 1 || !response[0].is_dict() || response[0].GetDict() != translations ||
        resources::Results::Result::FromValue(base::Value("message"))) {
        return 2;
    }

    base::Value::List args;
    args.Append(base::Value::Dict().Set("guestProcessId", 15).Set("guestRenderFrameId", 23));
    const auto request = choose::Params::Create(args);
    if (!request || request->request.guest_process_id != 15 || request->request.guest_render_frame_id != 23)
        return 3;
    args[0] = base::Value(base::Value::Dict().Set("guestProcessId", 15));
    if (choose::Params::Create(args))
        return 4;

    capture::Options options;
    options.can_request_audio_track = true;
    const auto selection = choose::Results::Create("stream", options);
    if (selection.size() != 2 || !selection[0].is_string() || selection[0].GetString() != "stream" ||
        !selection[1].is_dict() || selection[1].GetDict().FindBool("canRequestAudioTrack") != true) {
        return 5;
    }

    base::Value::List tabArgs;
    tabArgs.Append(base::Value());
    tabArgs.Append(base::Value::Dict().Set("url", "https://example.invalid/").Set("active", true));
    const auto update = tabs::Update::Params::Create(tabArgs);
    if (tabs::TAB_ID_NONE != -1 || !update || update->tab_id ||
        update->update_properties.url != "https://example.invalid/" ||
        update->update_properties.active != true || update->update_properties.pinned) {
        return 6;
    }
    tabArgs[1] = base::Value(base::Value::Dict().Set("active", "true"));
    if (tabs::Update::Params::Create(tabArgs))
        return 7;

    tabs::Tab tab;
    tab.id = 23;
    tab.url = "https://example.invalid/";
    const auto updatedTab = tabs::Update::Results::Create(tab);
    if (updatedTab.size() != 1 || !updatedTab[0].is_dict() ||
        updatedTab[0].GetDict().FindInt("id") != 23 ||
        updatedTab[0].GetDict().Find("title")) {
        return 8;
    }
}
