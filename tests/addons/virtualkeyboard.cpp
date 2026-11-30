#include <QApplication>
#include <QLineEdit>
#include <QVirtualKeyboardInputContext>

int main(int argc, char **argv)
{
    qputenv("QT_IM_MODULE", "qtvirtualkeyboard");
    QApplication app(argc, argv);
    QVirtualKeyboardInputContext context;
    QLineEdit editor;
    editor.show();
    editor.setFocus();
    app.processEvents();
    if (context.inputItem() != &editor)
        return 1;

    const QString text = QStringLiteral("Fil-C");
    context.setPreeditText(text);
    if (context.preeditText() != text || !editor.text().isEmpty())
        return 2;
    context.commit();
    return editor.text() == text && context.preeditText().isEmpty() ? 0 : 3;
}
