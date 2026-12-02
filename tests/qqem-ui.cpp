#include <QAbstractItemModel>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtGui/private/qshader_p.h>
#include <QtTest/qtest.h>

#include "effectmanager.h"
#include "fpshelper.h"
#include "nodeview.h"
#include "propertyhandler.h"
#include "qsbinspectorhelper.h"
#include "syntaxhighlighter.h"

namespace {

int fail(const char *message)
{
    qCritical().noquote() << message;
    return 1;
}

template<typename Predicate>
bool waitFor(Predicate ready)
{
    for (int retry = 0; retry < 100 && !ready(); ++retry)
        QTest::qWait(30);
    return ready();
}

QObject *findId(QObject *parent, const QString &id)
{
    if (auto *context = qmlContext(parent)) {
        if (auto *object = context->objectForName(id))
            return object;
    }
    for (auto *candidate : parent->findChildren<QObject *>()) {
        auto *context = qmlContext(candidate);
        if (context && context->nameForObject(candidate) == id)
            return candidate;
    }
    return nullptr;
}

void click(QQuickWindow *window, QQuickItem *item)
{
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier,
                      item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint());
}

QQuickItem *menuItem(QObject *menu, const QString &label)
{
    for (int index = 0; index < menu->property("count").toInt(); ++index) {
        QQuickItem *item = nullptr;
        if (QMetaObject::invokeMethod(menu, "itemAt", Qt::DirectConnection,
                                      Q_RETURN_ARG(QQuickItem *, item), Q_ARG(int, index)) && item
            && item->property("text").toString().remove(QLatin1Char('&')) == label) {
            return item;
        }
    }
    return nullptr;
}

QQuickItem *button(QObject *parent, const QString &label)
{
    for (auto *candidate : parent->findChildren<QQuickItem *>()) {
        if (candidate->property("text").toString() == label &&
            candidate->metaObject()->indexOfSignal("clicked()") >= 0)
            return candidate;
    }
    return nullptr;
}

} // namespace

int main(int argc, char **argv)
{
    QGuiApplication application(argc, argv);
    if (argc != 3)
        return fail("Expected the project directory and editor version");
    application.setOrganizationName(QStringLiteral("Qt Fil-C Regression"));
    application.setApplicationName(QStringLiteral("Qt Quick Effect Maker"));
    application.setApplicationVersion(QString::fromLatin1(argv[2]));
    qmlRegisterType<EffectManager>("QQEMLib", 1, 0, "EffectManager");
    qmlRegisterType<NodeView>("QQEMLib", 1, 0, "NodeViewItem");
    qmlRegisterType<FpsHelper>("QQEMLib", 1, 0, "FpsHelper");
    qmlRegisterType<SyntaxHighlighter>("QQEMLib", 1, 0, "SyntaxHighlighter");
    qmlRegisterType<QsbInspectorHelper>("QQEMLib", 1, 0, "QsbInspectorHelper");

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("g_argData"), &g_argData);
    engine.rootContext()->setContextProperty(QStringLiteral("g_propertyData"), &g_propertyData);
    engine.rootContext()->setContextProperty(QStringLiteral("buildQtVersion"), QStringLiteral(QT_VERSION_STR));
    engine.rootContext()->setContextProperty(QStringLiteral("qdsMode"), false);
    engine.load(QUrl(QStringLiteral("qrc:/qml/main.qml")));
    if (engine.rootObjects().size() != 1)
        return fail("The editor did not load one root object");
    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().front());
    if (!window || !waitFor([&] { return window->isExposed(); }))
        return fail("The editor window did not open");

    auto *dialog = findId(window, QStringLiteral("newProjectDialog"));
    auto *manager = window->property("effectManager").value<QObject *>();
    if (!dialog || !manager)
        return fail("The project dialog or effect manager is missing");
    auto *menu = findId(window, QStringLiteral("fileMenu"));
    auto *bar = window->property("menuBar").value<QQuickItem *>();
    if (!menu || !bar)
        return fail("The File menu is missing");
    const auto clickFileAction = [&](const QString &label) {
        if (!waitFor([&] { return !menu->property("visible").toBool(); }))
            return false;
        // File is the first entry in the editor's menu bar.
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier,
                          bar->mapToScene(QPointF(12, bar->height() / 2)).toPoint());
        if (!waitFor([&] { return menu->property("opened").toBool(); })) {
            qWarning() << "The File menu did not open";
            return false;
        }
        auto *action = menuItem(menu, label);
        if (!action || !action->isEnabled()) {
            qWarning() << "Unavailable File menu action" << label;
            return false;
        }
        click(window, action);
        return true;
    };
    if (!clickFileAction(QStringLiteral("New Project")) ||
        !waitFor([&] { return dialog->property("opened").toBool(); }))
        return fail("File > New Project did not open the creation dialog");

    const auto projectDirectory = QString::fromLocal8Bit(argv[1]);
    auto *name = findId(dialog, QStringLiteral("nameTextEdit"));
    auto *path = findId(dialog, QStringLiteral("pathTextEdit"));
    auto *ok = button(dialog, QStringLiteral("OK"));
    if (!name || !path || !ok || !name->setProperty("text", QStringLiteral("FilCEditor")) ||
        !path->setProperty("text", projectDirectory))
        return fail("Could not fill in the project dialog");
    click(window, ok);

    if (!waitFor([&] { return manager->property("hasProjectFilename").toBool()
                && !dialog->property("visible").toBool(); }))
        return fail("The editor did not finish creating the project");
    const auto projectFile = QUrl(manager->property("projectFilename").toString()).toLocalFile();
    const QDir projectFolder(projectDirectory);
    const auto expectedFile = projectFolder.filePath(QStringLiteral("FilCEditor/FilCEditor.qep"));
    const auto canonicalProject = QFileInfo(expectedFile).canonicalFilePath();
    if (canonicalProject.isEmpty() || QFileInfo(projectFile).canonicalFilePath() != canonicalProject)
        return fail("The editor did not create the project file in the chosen directory");

    auto *mainView = findId(window, QStringLiteral("mainView"));
    if (!mainView)
        return fail("The editor is missing the main view");
    auto *nodeView = mainView->property("nodeViewItem").value<QQuickItem *>();
    if (!nodeView)
        return fail("The editor is missing the node view");
    QQuickItem *nodeButton = nullptr;
    for (auto *candidate : nodeView->findChildren<QQuickItem *>()) {
        if (candidate->property("text").toString() == QStringLiteral("Add Node")) {
            auto *parent = candidate->parentItem();
            if (parent && parent->width() == 30 && parent->height() == 30) {
                nodeButton = parent;
                break;
            }
        }
    }
    auto *nodeDialog = findId(nodeView, QStringLiteral("addNodeDialog"));
    if (!nodeButton || !nodeDialog)
        return fail("The node view is missing the Add Node control or its dialog");
    click(window, nodeButton);
    if (!waitFor([&] { return nodeDialog->property("opened").toBool(); }))
        return fail("The Add Node dialog did not open");
    auto *nodesList = qobject_cast<QQuickItem *>(findId(nodeDialog, QStringLiteral("effectsListView")));
    if (!nodesList)
        return fail("The Add Node dialog is missing the effects list");
    auto *content = nodesList->property("contentItem").value<QQuickItem *>();
    if (!content)
        return fail("The effects list has no content item");
    QQuickItem *basic = nullptr;
    for (auto *candidate : content->childItems()) {
        if (candidate->property("section").toString() == QStringLiteral("basic"))
            basic = candidate;
    }
    if (!basic)
        return fail("The effects list has no basic section");
    click(window, basic);
    QQuickItem *brightness = nullptr;
    if (!waitFor([&] {
        for (auto *entry : content->childItems()) {
            if (!entry->isVisible() || entry->height() < 20)
                continue;
            for (auto *label : entry->childItems()) {
                if (label->property("text").toString() == QStringLiteral("BrightnessContrast"))
                    brightness = entry;
            }
        }
        return brightness != nullptr;
    })) {
        return fail("The basic section did not display the BrightnessContrast effect");
    }
    click(window, brightness);
    auto *add = button(nodeDialog, QStringLiteral("Add"));
    auto *nodes = nodeView->property("nodesModel").value<QAbstractItemModel *>();
    if (!add || !nodes || !add->isEnabled() ||
        nodeDialog->property("selectedNodeName").toString() != QStringLiteral("BrightnessContrast"))
        return fail("The BrightnessContrast effect could not be selected");
    const auto initialCount = nodes->rowCount();
    click(window, add);
    if (!waitFor([&] { return !nodeDialog->property("visible").toBool(); }) ||
        nodes->rowCount() != initialCount + 1 || !manager->property("unsavedChanges").toBool())
        return fail("Adding the effect did not mark the project as modified and add one node");

    if (!clickFileAction(QStringLiteral("Save")) ||
        !waitFor([&] { return !manager->property("unsavedChanges").toBool(); }))
        return fail("File > Save did not save the edited project");
    QFile saved(projectFile);
    if (!saved.open(QIODevice::ReadOnly) || !saved.readAll().contains("BrightnessContrast"))
        return fail("The saved project does not contain the BrightnessContrast effect");
    saved.close();
    if (!clickFileAction(QStringLiteral("Close Project")) ||
        !waitFor([&] { return !manager->property("hasProjectFilename").toBool(); }))
        return fail("File > Close Project did not close the saved project");
    auto *recentMenu = findId(window, QStringLiteral("recentProjectsMenu"));
    if (!recentMenu || !clickFileAction(QStringLiteral("Recent Projects")) ||
        !waitFor([&] { return recentMenu->property("opened").toBool(); }))
        return fail("The Recent Projects menu did not open");
    auto *project = menuItem(recentMenu, QStringLiteral("FilCEditor"));
    if (!project)
        return fail("Recent Projects did not contain the project just saved");
    click(window, project);
    if (!waitFor([&] { return manager->property("hasProjectFilename").toBool()
                && nodes->rowCount() == initialCount + 1 && !menu->property("visible").toBool(); }))
        return fail("Reopening the recent project did not restore the effect node");
    const auto reopened = QUrl(manager->property("projectFilename").toString()).toLocalFile();
    if (QFileInfo(reopened).canonicalFilePath() != canonicalProject)
        return fail("Recent Projects reopened a different file");

    auto *exportDialog = findId(window, QStringLiteral("exportEffectDialog"));
    if (!exportDialog || !clickFileAction(QStringLiteral("Export As")) ||
        !waitFor([&] { return exportDialog->property("opened").toBool(); }))
        return fail("File > Export As did not open the export dialog");
    auto *exportName = findId(exportDialog, QStringLiteral("nameTextEdit"));
    auto *exportPath = findId(exportDialog, QStringLiteral("pathTextEdit"));
    const QDir exportDirectory(projectFolder.filePath(QStringLiteral("export")));
    if (!exportName || !exportPath || !exportName->setProperty("text", QStringLiteral("FilCExport"))
        || !exportPath->setProperty("text", exportDirectory.absolutePath()))
        return fail("Could not fill in the effect export dialog");
    for (const auto *id : {"qmlComponentCheckBox", "qbsShadersCheckBox", "plainShadersCheckBox", "qrcCheckBox"}) {
        auto *option = qobject_cast<QQuickItem *>(findId(exportDialog, QString::fromLatin1(id)));
        if (!option)
            return fail("The export dialog is missing a required output option");
        if (!option->property("checked").toBool())
            click(window, option);
        if (!option->property("checked").toBool())
            return fail("An output option could not be selected");
    }
    auto *exportButton = button(exportDialog, QStringLiteral("OK"));
    if (!exportButton)
        return fail("The export dialog has no confirmation button");
    click(window, exportButton);
    const auto readExport = [&](const QString &filename) {
        QFile file(exportDirectory.filePath(filename));
        if (!file.open(QIODevice::ReadOnly))
            return QByteArray();
        return file.readAll();
    };
    if (!waitFor([&] { return !exportDialog->property("visible").toBool(); }))
        return fail("The export dialog did not close after confirmation");
    const auto component = readExport(QStringLiteral("FilCExport.qml"));
    const auto manifest = readExport(QStringLiteral("filcexport.qrc"));
    if (!component.contains("ShaderEffect") || !component.contains("filcexport.frag.qsb") ||
        !manifest.contains("FilCExport.qml") || !manifest.contains("filcexport.vert.qsb") ||
        !manifest.contains("filcexport.frag.qsb"))
        return fail("The exported QML or resource manifest is missing shader references");
    const auto vertex = QShader::fromSerialized(readExport(QStringLiteral("filcexport.vert.qsb")));
    const auto fragment = QShader::fromSerialized(readExport(QStringLiteral("filcexport.frag.qsb")));
    if (!vertex.isValid() || vertex.stage() != QShader::VertexStage ||
        !fragment.isValid() || fragment.stage() != QShader::FragmentStage ||
        !readExport(QStringLiteral("filcexport.vert")).contains("void main()") ||
        !readExport(QStringLiteral("filcexport.frag")).contains("void main()"))
        return fail("The export did not contain valid vertex and fragment shaders");
    qInfo() << "Verified project creation, node editing, save, reopen, and export through the QQEM editor";
    return 0;
}
