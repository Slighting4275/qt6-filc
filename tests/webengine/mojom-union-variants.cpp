#include "choice.mojom.h"

#if BLINK_MOJO_IMPL
#include "choice.mojom-blink.h"
#endif

#include <cstdint>
#include <string>
#include <type_traits>
#include <utility>

#if !defined(QT_FILC_UNION_SYNTAX_ONLY) && !defined(QT_FILC_UNION_OBJECTS_ONLY)
#include "mojo/core/embedder/embedder.h"
#endif

namespace {

namespace ordinary = example::mojom;

static_assert(static_cast<uint32_t>(ordinary::Choice::Tag::kLabel) == 3);
static_assert(static_cast<uint32_t>(ordinary::Choice::Tag::kNumber) == 7);
static_assert(std::is_same_v<ordinary::ChoicePtr, mojo::StructPtr<ordinary::Choice>>);
static_assert(std::is_same_v<ordinary::CounterPtr, mojo::InlinedStructPtr<ordinary::Counter>>);
static_assert(std::is_same_v<ordinary::Delivery::FetchResult, base::expected<ordinary::ChoicePtr, int32_t>>);
static_assert(std::is_same_v<ordinary::Delivery::FetchCallback,
                             base::OnceCallback<void(ordinary::Delivery::FetchResult)>>);
static_assert(std::is_same_v<ordinary::Delivery::FetchMojoCallback,
                             base::OnceCallback<void(ordinary::Delivery_Fetch_ResponseParam_ResultPtr)>>);
static_assert(std::is_same_v<ordinary::Delivery::FetchSyncResult, base::expected<bool, uint32_t>>);

#if BLINK_MOJO_IMPL
namespace blink = example::mojom::blink;
static_assert(std::is_same_v<decltype(blink::Choice::NewLabel(std::declval<::blink::String>())),
                             blink::ChoicePtr>);
static_assert(std::is_same_v<decltype(blink::Choice::NewOptions(std::declval<blink::OptionsPtr>())),
                             blink::ChoicePtr>);
static_assert(std::is_same_v<blink::Delivery::FetchResult, base::expected<blink::ChoicePtr, int32_t>>);
#endif

bool checkUnion()
{
    auto text = ordinary::Choice::NewLabel("text");
    auto clone = text.Clone();
    text->set_label(text->get_label());
    if (!text->is_label() || text->get_label() != "text" || !text.Equals(clone))
        return false;

    auto counter = ordinary::Counter::NewLeft(11);
    counter->set_right(19);
    if (counter->is_left() || !counter->is_right() || counter->get_right() != 19)
        return false;

    auto options = ordinary::Options::New(ordinary::Choice::NewNumber(42), std::move(counter));
    clone->set_options(std::move(options));
    if (!clone->is_options() || clone->get_options()->choice->get_number() != 42)
        return false;

#if defined(QT_FILC_UNION_OBJECTS_ONLY)
    return clone->get_options()->counter->get_right() == 19;
#else
    auto message = ordinary::Choice::SerializeAsMessage(&clone);
    ordinary::ChoicePtr result;
    return ordinary::Choice::DeserializeFromMessage(std::move(message), &result) &&
           clone.Equals(result) && result->get_options()->counter->get_right() == 19;
#endif
}

} // namespace

int main()
{
#if !defined(QT_FILC_UNION_SYNTAX_ONLY) && !defined(QT_FILC_UNION_OBJECTS_ONLY)
    mojo::core::Init();
#endif
    return checkUnion() ? 0 : 1;
}
