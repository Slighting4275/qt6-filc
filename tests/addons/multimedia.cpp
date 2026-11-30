#include <QAudioBuffer>
#include <QAudioDecoder>
#include <QBuffer>
#include <QCoreApplication>
#include <QDataStream>
#include <QTimer>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QByteArray wav;
    QDataStream header(&wav, QIODevice::WriteOnly);
    header.setByteOrder(QDataStream::LittleEndian);
    constexpr int samples = 128;
    header.writeRawData("RIFF", 4);
    header << quint32(36 + 2 * samples);
    header.writeRawData("WAVEfmt ", 8);
    header << quint32(16) << quint16(1) << quint16(1) << quint32(8000)
           << quint32(16000) << quint16(2) << quint16(16);
    header.writeRawData("data", 4);
    header << quint32(2 * samples);
    for (int index = 0; index < samples; ++index)
        header << qint16(123);

    QBuffer source(&wav);
    if (!source.open(QIODevice::ReadOnly))
        return 1;
    QAudioDecoder decoder;
    int decodedFrames = 0;
    QObject::connect(&decoder, &QAudioDecoder::bufferReady, &app, [&] {
        const QAudioBuffer buffer = decoder.read();
        if (buffer.format().channelCount() == 1 && buffer.format().sampleRate() == 8000)
            decodedFrames += buffer.frameCount();
    });
    QObject::connect(&decoder, &QAudioDecoder::finished, &app,
                     [&] { app.exit(decodedFrames == samples ? 0 : 2); });
    QTimer::singleShot(5000, &app, [&] { app.exit(3); });
    decoder.setSourceDevice(&source);
    decoder.start();
    return app.exec();
}
