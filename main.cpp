#include <QApplication>
#include <QDir>
#include <QMessageBox>
#include <QThread>
#include <QEvent>
#include <QAbstractButton>
#include <unistd.h>   // getuid()

#include "src/ui/MainWindow.h"
#include "src/ui/ThemeManager.h"
#include "src/core/Logger.h"
#include "src/core/AppConfig.h"

// ─────────────────────────────────────────────────────────────────────────────
// ButtonCursorFilter — fixes the IBeam cursor appearing on QPushButtons
//
// Root cause:
//   QPlainTextEdit sets IBeamCursor on itself. Qt's cursor inheritance walks
//   up the widget tree, so sibling/parent widgets without an explicit cursor
//   can inherit IBeam. QPushButton does not set ArrowCursor by default when
//   a stylesheet is active.
//
// Fix:
//   Install this event filter on QApplication. It intercepts QEvent::Polish
//   (fired after every widget is fully constructed and styled) and sets
//   ArrowCursor on any QAbstractButton — covers QPushButton, QToolButton, etc.
//
// This is the correct Qt-native solution. QSS does not support 'cursor'.
// ─────────────────────────────────────────────────────────────────────────────

class ButtonCursorFilter : public QObject
{
public:
    explicit ButtonCursorFilter(QObject* parent = nullptr) : QObject(parent) {}

protected:
    bool eventFilter(QObject* obj, QEvent* event) override
    {
        if (event->type() == QEvent::Polish) {
            if (auto* btn = qobject_cast<QAbstractButton*>(obj)) {
                btn->setCursor(Qt::ArrowCursor);
            }
        }
        return false;  // never consume the event
    }
};

// ─────────────────────────────────────────────────────────────────────────────
// main
// ─────────────────────────────────────────────────────────────────────────────

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("RecoveryToo");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("RecoveryToo");

    // ── Global button cursor fix ──────────────────────────────────────────────
    // Must be installed BEFORE the theme is applied so it catches the Polish
    // events fired during stylesheet application.
    app.installEventFilter(new ButtonCursorFilter(&app));

    // ── Apply dark theme ──────────────────────────────────────────────────────
    ThemeManager::instance().applyDarkTheme(app);

    // ── Initialize logger ─────────────────────────────────────────────────────
    AppConfig& cfg = AppConfig::instance();
    Logger::instance().setLogDirectory(cfg.logDirectory());
    Logger::instance().setMinLevel(LogLevel::DEBUG);

    LOG_INFO("RecoveryToo v1.0.0 starting");
    LOG_INFO_CAT("SYSTEM", QString("Qt version: %1").arg(QT_VERSION_STR));
    LOG_INFO_CAT("SYSTEM", QString("CPU cores: %1").arg(QThread::idealThreadCount()));

    // ── Root check ────────────────────────────────────────────────────────────
    if (::getuid() != 0) {
        LOG_WARN("Not running as root — raw disk access will fail");
        QMessageBox::warning(
            nullptr,
            "Root Privileges Required",
            "<b>RecoveryToo requires root privileges</b> for raw disk access.<br><br>"
            "Please restart with:<br>"
            "<code>sudo ./RecoveryToo</code><br><br>"
            "You can still explore the UI, but disk scanning will not work.");
    }

    // ── Launch main window ────────────────────────────────────────────────────
    MainWindow window;
    window.show();

    LOG_INFO("Main window shown");

    return app.exec();
}
