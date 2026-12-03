#include "third_party/blink/public/strings/grit/permission_element_generated_strings.h"
#include "third_party/blink/public/strings/grit/permission_element_strings.h"
#include "third_party/blink/renderer/core/html/html_permission_element_strings_map.h"

int main()
{
    static_assert(IDS_PERMISSION_REQUEST_CAMERA_de == 54980);
    static_assert(IDS_PERMISSION_REQUEST_CAMERA_fr == 55090);
    const auto french = blink::GetPermissionElementMessageId("fr", IDS_PERMISSION_REQUEST_CAMERA);
    const auto german = blink::GetPermissionElementMessageId("de", IDS_PERMISSION_REQUEST_CAMERA);
    const auto missing = blink::GetPermissionElementMessageId("zz", IDS_PERMISSION_REQUEST_CAMERA);
    return french == IDS_PERMISSION_REQUEST_CAMERA_fr && german == IDS_PERMISSION_REQUEST_CAMERA_de &&
            !missing ? 0 : 1;
}
