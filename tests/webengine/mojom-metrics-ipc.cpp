#include "components/metrics/dwa/mojom/dwa_interface.mojom-params-data.h"
#include "components/metrics/dwa/mojom/dwa_interface.mojom-shared-internal.h"
#include "components/metrics/public/mojom/histogram_fetcher.mojom-params-data.h"
#include "services/metrics/public/mojom/ukm_interface.mojom-params-data.h"
#include "services/metrics/public/mojom/ukm_interface.mojom-shared-internal.h"

#include <cstddef>
#include <type_traits>

using metrics::dwa::mojom::internal::DwaEntry_Data;
using metrics::dwa::mojom::internal::DwaRecorderFactory_CreateDwaRecorder_Params_Data;
using metrics::mojom::internal::ChildHistogramFetcher_GetChildNonPersistentHistogramData_ResponseParams_Data;
using metrics::mojom::internal::ChildHistogramFetcher_Ping_ResponseParams_Data;
using ukm::mojom::internal::UkmEntry_Data;
using ukm::mojom::internal::UkmRecorderFactory_CreateUkmRecorder_Params_Data;
using ukm::mojom::internal::UkmRecorderParameters_Data;

static_assert(sizeof(DwaEntry_Data) == 40);
static_assert(offsetof(DwaEntry_Data, metrics) == 32);
static_assert(sizeof(UkmEntry_Data) == 32);
static_assert(offsetof(UkmEntry_Data, metrics) == 24);
static_assert(sizeof(UkmRecorderParameters_Data) == 24);
static_assert(sizeof(DwaRecorderFactory_CreateDwaRecorder_Params_Data) == 24);
static_assert(sizeof(UkmRecorderFactory_CreateUkmRecorder_Params_Data) == 24);
static_assert(sizeof(ChildHistogramFetcher_Ping_ResponseParams_Data) == 8);
static_assert(sizeof(ChildHistogramFetcher_GetChildNonPersistentHistogramData_ResponseParams_Data) == 16);
static_assert(std::is_same_v<decltype(UkmRecorderFactory_CreateUkmRecorder_Params_Data::receiver),
                             mojo::internal::Handle_Data>);
static_assert(std::is_same_v<decltype(UkmRecorderFactory_CreateUkmRecorder_Params_Data::client_remote),
                             mojo::internal::Interface_Data>);
