#include "third_party/blink/renderer/bindings/core/v8/v8_observable_array_css_style_sheet.h"
#include "third_party/blink/renderer/bindings/modules/v8/v8_observable_array_speech_recognition_phrase.h"

#include <type_traits>

template <typename Array, typename Element>
consteval bool HasObservableArrayContract() {
  using Value = blink::Member<Element>;
  using SetCallback = void (*)(blink::GarbageCollectedMixin*, blink::ScriptState*,
                               Array&, typename Array::size_type, Value&);
  using DeleteCallback = void (*)(blink::GarbageCollectedMixin*, blink::ScriptState*,
                                  Array&, typename Array::size_type);
  return std::is_base_of_v<blink::bindings::ObservableArrayImplHelper<Value>, Array> &&
         std::is_same_v<typename Array::value_type, Value> &&
         std::is_same_v<typename Array::SetAlgorithmCallback, SetCallback> &&
         std::is_same_v<typename Array::DeleteAlgorithmCallback, DeleteCallback> &&
         std::is_constructible_v<Array, blink::GarbageCollectedMixin*, SetCallback, DeleteCallback>;
}

static_assert(HasObservableArrayContract<blink::V8ObservableArrayCSSStyleSheet, blink::CSSStyleSheet>());
static_assert(HasObservableArrayContract<blink::V8ObservableArraySpeechRecognitionPhrase,
                                         blink::SpeechRecognitionPhrase>());
