#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

int main(int argc, char** argv)
{
    if (argc != 5)
        return 2;
    try {
        std::ofstream fixture(std::filesystem::path(argv[4]), std::ios::binary);
        fixture.exceptions(std::ios::badbit | std::ios::failbit);
        fixture << "<!doctype html><meta charset=utf-8><output id=result>pending</output><script>\n";
        for (int i = 1; i < 4; ++i) {
            std::ifstream source(argv[i], std::ios::binary);
            if (!source)
                throw std::runtime_error("Cannot read Mojo bindings");
            fixture << source.rdbuf() << '\n';
        }
        fixture << R"(
function check(value, message) {
  if (!value) throw Error(message);
}
const mime = extensions.mimeHandler;
const codec = mojo.internal;
let pdfAttributes;
let showBeforeUnload;
const implementation = {
  getStreamInfo() {
    return Promise.resolve({streamInfo: new mime.StreamInfo({
      mimeType: 'application/pdf', originalUrl: 'https://example.test/document.pdf',
      streamUrl: 'https://example.test/stream', tabId: 19,
      responseHeaders: new Map([['Content-Type', 'application/pdf']]), embedded: true
    })});
  },
  setPdfPluginAttributes(attributes) { pdfAttributes = attributes; },
  setShowBeforeUnloadDialog(show) {
    showBeforeUnload = show;
    return Promise.resolve({});
  }
};

function connect(type, oneWay, requestReply) {
  const stub = new type.stubClass(implementation);
  function validator(message, ordinal) {
    const checked = new codec.Validator(message);
    check(checked.validateMessageHeader() === codec.validationError.NONE, 'message header');
    check(message.getName() === ordinal, 'message ID');
    return checked;
  }
  return new type.proxyClass({
    accept(message) {
      check(type.validateRequest(validator(message, oneWay)) === codec.validationError.NONE, 'request layout');
      return stub.accept(message);
    },
    acceptAndExpectResponse(message) {
      check(type.validateRequest(validator(message, requestReply)) === codec.validationError.NONE, 'method layout');
      return new Promise(resolve => check(stub.acceptWithResponder(message, {
        accept(response) {
          check(type.validateResponse(validator(response, requestReply)) === codec.validationError.NONE, 'response layout');
          resolve(response);
        }
      }), 'dispatch'));
    }
  });
}

check(typeof extensions.KeepAlivePtr === 'function', 'keep-alive interface');
const proxy = connect(mime.MimeHandlerService, 1210615718, 1529289612);
const unload = connect(mime.BeforeUnloadControl, undefined, 1892762389);
proxy.setPdfPluginAttributes(new mime.PdfPluginAttributes({backgroundColor: 4278255360, allowJavascript: true}));
check(pdfAttributes.allowJavascript && pdfAttributes.backgroundColor === 4278255360, 'PDF attributes');
Promise.all([proxy.getStreamInfo(), unload.setShowBeforeUnloadDialog(true)]).then(([{streamInfo}]) => {
  check(streamInfo.tabId === 19 && streamInfo.embedded &&
      streamInfo.responseHeaders.get('Content-Type') === 'application/pdf', 'MIME response');
  check(showBeforeUnload === true, 'before-unload request');
  document.getElementById('result').textContent = 'extension Mojo wire checks passed';
});
</script>
)";
        fixture.close();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
