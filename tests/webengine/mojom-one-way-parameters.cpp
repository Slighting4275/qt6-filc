#include "components/metrics/dwa/dwa_builders.h"
#include "components/metrics/dwa/mojom/dwa_interface.mojom.h"
#include "components/metrics/public/mojom/single_sample_metrics.mojom.h"
#include "mojo/public/cpp/bindings/remote.h"
#include "services/metrics/public/cpp/ukm_builders.h"
#include "services/metrics/public/mojom/ukm_interface.mojom.h"
#include "services/metrics/ukm_recorder_factory_impl.h"

#include <utility>

void compileSampleMetric(
        mojo::Remote<metrics::mojom::SingleSampleMetricsProvider> &provider,
        mojo::PendingReceiver<metrics::mojom::SingleSampleMetric> receiver)
{
    provider->AcquireSingleSampleMetric("Filc.Sample", 1, 100, 25, 0, std::move(receiver));
}

void compileMetricsEntries(
        mojo::Remote<metrics::dwa::mojom::DwaRecorderInterface> &dwa,
        mojo::Remote<ukm::mojom::UkmRecorderInterface> &ukm,
        metrics::dwa::mojom::DwaEntryPtr dwaEntry, ukm::mojom::UkmEntryPtr ukmEntry)
{
    dwa->AddEntry(std::move(dwaEntry));
    ukm->AddEntry(std::move(ukmEntry));
    ukm->UpdateSourceURL(1, "https://example.invalid/");
}

void compileMetricsFactory(
        mojo::Remote<ukm::mojom::UkmRecorderFactory> &factory,
        mojo::PendingReceiver<ukm::mojom::UkmRecorderInterface> receiver,
        mojo::PendingRemote<ukm::mojom::UkmRecorderClientInterface> client)
{
    factory->CreateUkmRecorder(std::move(receiver), std::move(client));
}
