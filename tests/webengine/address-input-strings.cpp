#include "third_party/libaddressinput/messages.h"

#include <string_view>

const char *GetString(int id);

int main()
{
    static_assert(IDS_LIBADDRESSINPUT_COUNTRY_OR_REGION_LABEL == 45040);
    static_assert(IDS_LIBADDRESSINPUT_LOCALITY_LABEL == 45041);
    const auto *region = GetString(IDS_LIBADDRESSINPUT_COUNTRY_OR_REGION_LABEL);
    const auto *city = GetString(IDS_LIBADDRESSINPUT_LOCALITY_LABEL);
    if (!region || !city || std::string_view(region) != "Country / Region" ||
        std::string_view(city) != "City" || GetString(0))
        return 1;
}
