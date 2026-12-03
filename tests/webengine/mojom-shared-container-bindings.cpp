#include "mojo/public/cpp/base/big_buffer_mojom_traits.h"
#include "mojo/public/cpp/base/big_string_mojom_traits.h"
#include "mojo/public/cpp/base/byte_string_mojom_traits.h"
#include "mojo/public/cpp/base/file_info_mojom_traits.h"
#include "mojo/public/cpp/base/file_mojom_traits.h"
#include "mojo/public/cpp/base/time_mojom_traits.h"
#include "mojo/public/cpp/base/values_mojom_traits.h"
#include "mojo/public/mojom/base/big_buffer.mojom-send-validation.h"
#include "mojo/public/mojom/base/big_string.mojom-send-validation.h"
#include "mojo/public/mojom/base/byte_string.mojom-send-validation.h"
#include "mojo/public/mojom/base/error.mojom-send-validation.h"
#include "mojo/public/mojom/base/file.mojom-send-validation.h"
#include "mojo/public/mojom/base/file_info.mojom-send-validation.h"
#include "mojo/public/mojom/base/generic_pending_receiver.mojom-data-view.h"
#include "mojo/public/mojom/base/jserror.mojom-send-validation.h"
#include "mojo/public/mojom/base/jserror.mojom-shared.h"
#include "mojo/public/mojom/base/shared_memory.mojom-data-view.h"
#include "mojo/public/mojom/base/values.mojom-send-validation.h"
#include "mojo/public/mojom/base/version.mojom-shared.h"

#include <optional>
#include <string>
#include <type_traits>
#include <utility>

struct ErrorFields {
    std::optional<std::string> name;
    std::optional<std::string> cause;
    std::optional<std::string> message;
};

struct ApiError {
    mojo_base::mojom::Code code;
    std::string message;
};

template <>
struct mojo::StructTraits<mojo_base::mojom::ErrorDataView, ApiError> {
    static auto code(const ApiError &value) { return value.code; }
    static const auto &message(const ApiError &value) { return value.message; }

    static bool Read(mojo_base::mojom::ErrorDataView input, ApiError *output)
    {
        return input.ReadCode(&output->code) && input.ReadMessage(&output->message);
    }
};

template <>
struct mojo::StructTraits<mojo_base::mojom::JsErrorDataView, ErrorFields> {
    static const auto &name(const ErrorFields &value) { return value.name; }
    static const auto &cause(const ErrorFields &value) { return value.cause; }
    static const auto &message(const ErrorFields &value) { return value.message; }

    static bool Read(mojo_base::mojom::JsErrorDataView input, ErrorFields *output)
    {
        return input.ReadName(&output->name) && input.ReadCause(&output->cause) &&
               input.ReadMessage(&output->message);
    }
};

static_assert(sizeof(mojo_base::mojom::internal::ByteString_Data) == 16);
static_assert(sizeof(mojo_base::mojom::internal::Version_Data) == 16);
static_assert(sizeof(mojo_base::mojom::internal::JsError_Data) == 32);
static_assert(sizeof(mojo_base::mojom::internal::File_Data) == 16);
static_assert(sizeof(mojo_base::mojom::internal::Error_Data) == 24);
static_assert(sizeof(mojo_base::mojom::internal::FileInfo_Data) == 48);
static_assert(sizeof(mojo_base::mojom::internal::BigBuffer_Data) == 16);
static_assert(sizeof(mojo_base::mojom::internal::BigString_Data) == 24);
static_assert(static_cast<uint32_t>(mojo_base::mojom::BigBufferDataView::Tag::kBytes) == 0);
static_assert(static_cast<uint32_t>(mojo_base::mojom::BigBufferDataView::Tag::kSharedMemory) == 1);
static_assert(static_cast<uint32_t>(mojo_base::mojom::BigBufferDataView::Tag::kInvalidBuffer) == 2);
static_assert(std::is_same_v<decltype(std::declval<mojo_base::mojom::ErrorDataView>().code()),
                             mojo_base::mojom::Code>);
static_assert(std::is_same_v<decltype(std::declval<mojo_base::mojom::FileDataView &>().TakeFd()),
                             mojo::PlatformHandle>);
static_assert(std::is_same_v<decltype(std::declval<mojo_base::mojom::GenericPendingReceiverDataView &>()
                                     .TakeReceivingPipe()), mojo::ScopedMessagePipeHandle>);
static_assert(std::is_same_v<decltype(std::declval<mojo_base::mojom::ReadOnlySharedMemoryRegionDataView &>()
                                     .TakeBuffer()), mojo::ScopedSharedBufferHandle>);

void compileSharedContainerBindings(mojo::Message &message, std::string &bytes, ErrorFields &error,
                                    base::File &file, ApiError &apiError)
{
    using namespace mojo::internal;
    using namespace mojo_base::mojom;

    MessageFragment<internal::ByteString_Data> byteFragment(message);
    Serialize<ByteStringDataView>(bytes, byteFragment);
    Serialize<ByteStringDataView, SendValidation::kWarning>(bytes, byteFragment);

    MessageFragment<internal::JsError_Data> errorFragment(message);
    Serialize<JsErrorDataView>(error, errorFragment);
    Serialize<JsErrorDataView, SendValidation::kWarning>(error, errorFragment);
    Deserialize<JsErrorDataView>(errorFragment.data(), &error, &message);

    MessageFragment<internal::File_Data> fileFragment(message);
    Serialize<FileDataView>(file, fileFragment);
    Serialize<FileDataView, SendValidation::kWarning>(file, fileFragment);

    MessageFragment<internal::Error_Data> apiErrorFragment(message);
    Serialize<ErrorDataView>(apiError, apiErrorFragment);
    Serialize<ErrorDataView, SendValidation::kWarning>(apiError, apiErrorFragment);
    Deserialize<ErrorDataView>(apiErrorFragment.data(), &apiError, &message);
}

void compileSharedCompositeBindings(mojo::Message &message, base::File::Info &info,
                                    mojo_base::BigBuffer &buffer, std::string &text,
                                    base::Value &value)
{
    using namespace mojo::internal;
    using namespace mojo_base::mojom;

    MessageFragment<internal::FileInfo_Data> infoFragment(message);
    Serialize<FileInfoDataView>(info, infoFragment);
    Serialize<FileInfoDataView, SendValidation::kWarning>(info, infoFragment);
    Deserialize<FileInfoDataView>(infoFragment.data(), &info, &message);

    MessageFragment<internal::BigBuffer_Data> bufferFragment(message);
    Serialize<BigBufferDataView>(buffer, bufferFragment, false);
    Serialize<BigBufferDataView, SendValidation::kWarning>(buffer, bufferFragment, false);
    Deserialize<BigBufferDataView>(bufferFragment.data(), &buffer, &message);

    MessageFragment<internal::BigString_Data> stringFragment(message);
    Serialize<BigStringDataView>(text, stringFragment);
    Serialize<BigStringDataView, SendValidation::kWarning>(text, stringFragment);
    Deserialize<BigStringDataView>(stringFragment.data(), &text, &message);

    MessageFragment<internal::Value_Data> valueFragment(message);
    Serialize<ValueDataView>(value, valueFragment, false);
    Serialize<ValueDataView, SendValidation::kWarning>(value, valueFragment, false);
    Deserialize<ValueDataView>(valueFragment.data(), &value, &message);
}
