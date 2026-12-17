#include "renderer-sandbox-check.h"

#include <QApplication>
#include <QBuffer>
#include <QTimer>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineUrlRequestJob>
#include <QWebEngineUrlScheme>
#include <QWebEngineUrlSchemeHandler>

#include <cstdio>
#include <functional>
#include <string_view>

namespace {

const char kPage[] = R"HTML(<!doctype html>
<meta charset="utf-8">
<script>
async function descriptionWithCandidates(peer, description, requireMdns) {
  await peer.setLocalDescription(description);
  if (peer.iceGatheringState !== 'complete') {
    await new Promise(resolve => {
      function changed() {
        if (peer.iceGatheringState === 'complete') {
          peer.removeEventListener('icegatheringstatechange', changed);
          resolve();
        }
      }
      peer.addEventListener('icegatheringstatechange', changed);
    });
  }
  const local = peer.localDescription;
  if (requireMdns) {
    const candidates = local.sdp.split('\r\n').filter(line => line.startsWith('a=candidate:'));
    if (!candidates.length) throw new Error('No mDNS candidates in the local description');
    for (const candidate of candidates) {
      const fields = candidate.split(' ');
      if (fields[6] !== 'typ' || fields[7] !== 'host' || !fields[4].endsWith('.local')) {
        throw new Error('Expected only mDNS host candidates in the local description');
      }
    }
  }
  return local;
}

async function checkWebRtc(requireMdns) {
  if (typeof RTCPeerConnection !== 'function') throw new Error('WebRTC unavailable');
  const sender = new RTCPeerConnection({iceServers: []});
  const receiver = new RTCPeerConnection({iceServers: []});
  try {
    receiver.addEventListener('datachannel', ({channel}) => {
      channel.addEventListener('message', ({data}) => channel.send(data));
    });
    const channel = sender.createDataChannel('qt-filc-loopback');
    const echo = new Promise(resolve => {
      channel.addEventListener('message', ({data}) => resolve(data), {once: true});
    });
    channel.addEventListener('open', () => channel.send('filc-webrtc'), {once: true});
    await receiver.setRemoteDescription(
        await descriptionWithCandidates(sender, await sender.createOffer(), requireMdns));
    await sender.setRemoteDescription(
        await descriptionWithCandidates(receiver, await receiver.createAnswer(), requireMdns));
    const message = await echo;
    if (message !== 'filc-webrtc') throw new Error('data channel echo mismatch');
    return (requireMdns ? 'OK|webrtc-mdns|' : 'OK|webrtc|') + message;
  } finally {
    sender.close();
    receiver.close();
  }
}

async function checkWebGpu() {
  if (!navigator.gpu) throw new Error('WebGPU unavailable');
  const adapter = await navigator.gpu.requestAdapter();
  if (!adapter) throw new Error('WebGPU adapter unavailable');
  const device = await adapter.requestDevice();
  try {
    device.pushErrorScope('validation');
    const values = device.createBuffer({
      size: 12, usage: GPUBufferUsage.STORAGE |
          GPUBufferUsage.COPY_SRC | GPUBufferUsage.COPY_DST,
    });
    const readback = device.createBuffer({
      size: 12, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ,
    });
    device.queue.writeBuffer(values, 0, new Uint32Array([20, 22, 0]));
    const module = device.createShaderModule({code: `
      @group(0) @binding(0) var<storage, read_write> values: array<u32>;
      @compute @workgroup_size(1) fn main() {
        values[2] = values[0] + values[1];
      }
    `});
    const pipeline = await device.createComputePipelineAsync({
      layout: 'auto', compute: {module, entryPoint: 'main'},
    });
    const bindings = device.createBindGroup({
      layout: pipeline.getBindGroupLayout(0),
      entries: [{binding: 0, resource: {buffer: values}}],
    });
    const encoder = device.createCommandEncoder();
    const pass = encoder.beginComputePass();
    pass.setPipeline(pipeline);
    pass.setBindGroup(0, bindings);
    pass.dispatchWorkgroups(1);
    pass.end();
    encoder.copyBufferToBuffer(values, 0, readback, 0, 12);
    device.queue.submit([encoder.finish()]);
    const validationError = await device.popErrorScope();
    if (validationError) throw validationError;
    await readback.mapAsync(GPUMapMode.READ);
    const sum = new Uint32Array(readback.getMappedRange())[2];
    readback.unmap();
    if (sum !== 42) throw new Error('compute readback mismatch: ' + sum);
    return 'OK|webgpu|' + sum;
  } finally {
    device.destroy();
  }
}

const check = location.pathname === '/webgpu' ? checkWebGpu :
    () => checkWebRtc(location.pathname === '/webrtc-mdns');
(async () => {
  try {
    if (!isSecureContext) throw new Error('test page requires a secure context');
    window.__result = await check();
  } catch (error) {
    window.__result = 'FAIL|' + error.message;
  }
})();
</script>
)HTML";

class FixtureHandler final : public QWebEngineUrlSchemeHandler {
  void requestStarted(QWebEngineUrlRequestJob* job) override {
    auto* page = new QBuffer(job);
    page->setData(QByteArray::fromRawData(kPage, sizeof(kPage) - 1));
    page->open(QIODevice::ReadOnly);
    job->reply("text/html", page);
  }
};

}  // namespace

int main(int argc, char** argv) {
  const std::string_view feature = argc == 2 ? argv[1] : "";
  const bool webRtc = feature == "webrtc" || feature == "webrtc-mdns";
  if (!webRtc && feature != "webgpu") {
    std::fprintf(stderr, "usage: realtime-graphics-smoke webrtc|webrtc-mdns|webgpu\n");
    return 2;
  }
  const auto featureName = QString::fromUtf8(feature.data());
  const auto expected = QStringLiteral("OK|") + featureName +
      (webRtc ? QStringLiteral("|filc-webrtc") : QStringLiteral("|42"));
  QWebEngineUrlScheme scheme("filc-feature-smoke");
  scheme.setSyntax(QWebEngineUrlScheme::Syntax::Host);
  scheme.setFlags(QWebEngineUrlScheme::SecureScheme);
  QWebEngineUrlScheme::registerScheme(scheme);

  QApplication app(argc, argv);
  FixtureHandler handler;
  QWebEngineProfile profile;
  profile.installUrlSchemeHandler(scheme.name(), &handler);
  std::function<void()> poll;
  QWebEnginePage page(&profile);
  QObject::connect(&page, &QWebEnginePage::renderProcessTerminated, &app,
                   [&](QWebEnginePage::RenderProcessTerminationStatus, int code) {
    std::fprintf(stderr, "[feature-smoke] renderer terminated with code %d\n", code);
    app.exit(3);
  });
  QObject::connect(&page, &QWebEnginePage::loadFinished, &app, [&](bool ok) {
    if (ok) {
      poll();
    } else {
      std::fprintf(stderr, "[feature-smoke] fixture failed to load\n");
      app.exit(3);
    }
  });
  poll = [&] {
    page.runJavaScript("window.__result", [&](const QVariant& value) {
      const auto result = value.toString();
      if (result.isEmpty()) {
        QTimer::singleShot(50, &app, poll);
        return;
      }
      std::fprintf(stderr, "[feature-smoke] %s\n", qPrintable(result));
      if (result != expected) {
        app.exit(4);
      } else {
        const bool sandboxed =
            webengine_smoke::CheckRendererSandbox("feature-smoke", page.renderProcessPid());
        app.exit(sandboxed ? 0 : 5);
      }
    });
  };
  QTimer::singleShot(45000, &app, [&] {
    std::fprintf(stderr, "[feature-smoke] timed out\n");
    app.exit(6);
  });
  page.load(QUrl(QStringLiteral("filc-feature-smoke://local/") + featureName));
  return app.exec();
}
