#pragma once

#include <QMainWindow>
#include <QStackedWidget>
#include <QListWidget>
#include <QLabel>
#include <QSplitter>
#include <memory>

#include "../core/Logger.h"
#include "../core/AppConfig.h"
#include "../disk/DiskManager.h"

// Forward declarations
class DashboardPage;
class DeviceSelectionPage;
class ScanConfigPage;
class ScanMonitorPage;
class RecoveryExplorerPage;
class FilePreviewPage;
class SettingsPage;
class ForensicLogPage;
class StatusBarWidget;

// ─────────────────────────────────────────────────────────────────────────────
// MainWindow — application shell
//
// Layout:
//   ┌─────────────────────────────────────────────────────┐
//   │  Title Bar / Menu Bar                               │
//   ├──────────┬──────────────────────────────────────────┤
//   │          │                                          │
//   │  Nav     │   QStackedWidget (pages)                 │
//   │  Sidebar │                                          │
//   │          │                                          │
//   ├──────────┴──────────────────────────────────────────┤
//   │  Status Bar                                         │
//   └─────────────────────────────────────────────────────┘
// ─────────────────────────────────────────────────────────────────────────────

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

public slots:
    void navigateTo(int pageIndex);

private:
    void setupUi();
    void setupMenuBar();
    void setupSidebar();
    void setupPages();
    void setupStatusBar();
    void connectSignals();

    // Widgets
    QSplitter*          m_splitter{nullptr};
    QListWidget*        m_sidebar{nullptr};
    QStackedWidget*     m_stack{nullptr};
    StatusBarWidget*    m_statusBar{nullptr};

    // Pages
    DashboardPage*          m_dashboardPage{nullptr};
    DeviceSelectionPage*    m_devicePage{nullptr};
    ScanConfigPage*         m_scanConfigPage{nullptr};
    ScanMonitorPage*        m_scanMonitorPage{nullptr};
    RecoveryExplorerPage*   m_explorerPage{nullptr};
    FilePreviewPage*        m_previewPage{nullptr};
    SettingsPage*           m_settingsPage{nullptr};
    ForensicLogPage*        m_logPage{nullptr};

    // Shared resources
    std::shared_ptr<DiskManager> m_diskManager;
};
