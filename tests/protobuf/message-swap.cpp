#include <google/protobuf/descriptor.pb.h>

#include <cstdio>
#include <initializer_list>
#include <utility>

int main()
{
    // Exercise both inline and heap-backed repeated field storage.
    for (const int count : {1, 2}) {
        google::protobuf::FeatureSetDefaults original;
        original.add_defaults()->set_edition(google::protobuf::EDITION_2023);
        if (count == 2)
            original.add_defaults()->set_edition(google::protobuf::EDITION_2024);

        google::protobuf::FeatureSetDefaults moved(std::move(original));
        if (!original.defaults().empty() || moved.defaults_size() != count)
            return 1;

        int edition = google::protobuf::EDITION_2023;
        for (const auto &value : moved.defaults()) {
            if (value.edition() != edition++)
                return 2;
        }
    }
    std::puts("Moved messages preserve repeated fields");
}
