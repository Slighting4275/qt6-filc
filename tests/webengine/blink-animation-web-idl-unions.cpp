#include "third_party/blink/renderer/bindings/core/v8/v8_animation_trigger_options.h"
#include "third_party/blink/renderer/bindings/core/v8/v8_timeline_range_offset.h"
#include "third_party/blink/renderer/bindings/core/v8/v8_union_cssnumericvalue_double.h"
#include "third_party/blink/renderer/bindings/core/v8/v8_union_cssnumericvalue_string_unrestricteddouble.h"
#include "third_party/blink/renderer/bindings/core/v8/v8_union_double_string_timelinerangeoffset.h"
#include "third_party/blink/renderer/bindings/core/v8/v8_union_string_timelinerangeoffset.h"

#include <type_traits>
#include <utility>

using namespace blink;

static_assert(std::is_same_v<
              decltype(std::declval<const V8UnionCSSNumericValueOrDouble&>().GetAsCSSNumericValue()),
              CSSNumericValue*>);
static_assert(std::is_same_v<
              decltype(std::declval<const V8UnionCSSNumericValueOrStringOrUnrestrictedDouble&>()
                           .GetAsUnrestrictedDouble()), double>);
static_assert(std::is_same_v<
              decltype(std::declval<const V8UnionStringOrTimelineRangeOffset&>().GetAsTimelineRangeOffset()),
              TimelineRangeOffset*>);
static_assert(std::is_same_v<
              decltype(std::declval<const V8UnionDoubleOrStringOrTimelineRangeOffset&>().GetAsString()),
              const String&>);
static_assert(std::is_same_v<decltype(std::declval<const TimelineRangeOffset&>().offset()), CSSNumericValue*>);
static_assert(std::is_same_v<decltype(std::declval<const TimelineRangeOffset&>().rangeName()), V8TimelineRange>);
static_assert(std::is_same_v<decltype(std::declval<const AnimationTriggerOptions&>().rangeStart()),
                             V8UnionStringOrTimelineRangeOffset*>);
static_assert(std::is_same_v<decltype(std::declval<const AnimationTriggerOptions&>().exitRangeEnd()),
                             V8UnionStringOrTimelineRangeOffset*>);
static_assert(std::is_same_v<decltype(std::declval<const AnimationTriggerOptions&>().timeline()), AnimationTimeline*>);
