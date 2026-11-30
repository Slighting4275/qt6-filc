// Smoke test: Qt Widgets, SQLite, D-Bus and TLS, all compiled with Fil-C.
#include <QApplication>
#include <QDBusConnection>
#include <QLabel>
#include <QPushButton>
#include <QtPlugin>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSslSocket>
#include <QTimer>
#include <QVBoxLayout>
#include <cstdio>

#ifdef QT_STATIC
Q_IMPORT_PLUGIN(QXcbIntegrationPlugin)
Q_IMPORT_PLUGIN(QMinimalIntegrationPlugin)
Q_IMPORT_PLUGIN(QOffscreenIntegrationPlugin)
Q_IMPORT_PLUGIN(QSQLiteDriverPlugin)
Q_IMPORT_PLUGIN(QTlsBackendOpenSSL)
#endif

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(":memory:");
    db.open();
    QSqlQuery q;
    q.exec("SELECT sqlite_version()");
    q.next();
    const QString sqlite = q.value(0).toString();
    const bool dbus = QDBusConnection::systemBus().isConnected();
    const QString tls = QSslSocket::sslLibraryVersionString();
#ifdef __FILC__
    const char *compiler = "Fil-C";
#else
    const char *compiler = "not Fil-C";
#endif
    std::printf("compiler=%s platform=%s sqlite=%s systemBus=%d tls=%s\n", compiler,
                qPrintable(QGuiApplication::platformName()), qPrintable(sqlite), dbus, qPrintable(tls));
    QWidget w;
    w.setWindowTitle("Qt on Fil-C");
    auto *l = new QVBoxLayout(&w);
    l->addWidget(new QLabel(QString("Qt %1 built with %2\nSQLite %3 · system bus %4 · %5")
                                .arg(qVersion(), compiler, sqlite, dbus ? "connected" : "unavailable", tls)));
    auto *b = new QPushButton("Close");
    QObject::connect(b, &QPushButton::clicked, &w, &QWidget::close);
    l->addWidget(b);
    w.resize(460, 140);
    w.show();
    if (argc > 1) {
        QTimer::singleShot(1500, [&] {
            w.grab().save(argv[1]);
            app.quit();
        });
    }
    return app.exec();
}
