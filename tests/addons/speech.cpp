#include <QAudioFormat>
#include <QCoreApplication>
#include <QDebug>
#include <QLocale>
#include <QTextToSpeech>
#include <QTimer>

#include <algorithm>

namespace {

int testDispatcher(QCoreApplication &app, const QString &engine)
{
    QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
    QTextToSpeech speech(engine);
    if (speech.state() != QTextToSpeech::Ready || speech.availableVoices().isEmpty()) {
        qCritical() << "Speech Dispatcher did not initialize a voice" << speech.errorString();
        return 2;
    }

    bool speaking = false;
    QObject::connect(&speech, &QTextToSpeech::stateChanged, &app, [&](QTextToSpeech::State state) {
        if (state == QTextToSpeech::Speaking)
            speaking = true;
        else if (state == QTextToSpeech::Ready && speaking)
            app.exit(0);
        else if (state == QTextToSpeech::Error) {
            qCritical() << "Speech Dispatcher reported an error" << speech.errorString();
            app.exit(3);
        }
    });
    QTimer::singleShot(10'000, &app, [&] {
        qCritical() << "Timed out waiting for Speech Dispatcher to finish an utterance";
        app.exit(4);
    });
    QTimer::singleShot(0, &app, [&] { speech.say(QStringLiteral("Testing Fil C speech output.")); });
    const auto result = app.exec();
    if (!result)
        qInfo() << "Speech Dispatcher found voices and reported speech start and completion";
    return result;
}

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const auto engine = argc > 1 ? QString::fromLatin1(argv[1]) : QStringLiteral("mock");
    const bool mock = engine == QStringLiteral("mock");
    if (!QTextToSpeech::availableEngines().contains(engine))
        return 1;
    if (engine == QStringLiteral("speechd"))
        return testDispatcher(app, engine);

    QTextToSpeech speech(engine);
    if (speech.state() != QTextToSpeech::Ready || speech.availableVoices().isEmpty())
        return 2;

    bool receivedPcm = false;
    QObject::connect(&speech, &QTextToSpeech::stateChanged, &app, [&](QTextToSpeech::State state) {
        if (state == QTextToSpeech::Ready)
            app.exit(receivedPcm ? 0 : 3);
        else if (state == QTextToSpeech::Error)
            app.exit(5);
    });
    QTimer::singleShot(5000, &app, [&] { app.exit(4); });
    QTimer::singleShot(0, &app, [&] {
        speech.synthesize(QStringLiteral("Fil C speech test"), [&](const QAudioFormat &format, const QByteArray &data) {
            if (mock) {
                receivedPcm |= format.sampleRate() == 22050 && format.channelCount() == 1
                        && format.sampleFormat() == QAudioFormat::Int16 && !data.isEmpty();
            } else {
                receivedPcm |= format.isValid() && std::any_of(data.begin(), data.end(), [](char sample) {
                    return sample != 0;
                });
            }
        });
    });
    return app.exec();
}
