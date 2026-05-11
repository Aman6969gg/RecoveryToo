#include "MainWindow.h"
#include "DashboardPage.h"
#include "DeviceSelectionPage.h"
#include "ScanConfigPage.h"
#include "ScanMonitorPage.h"
#include "RecoveryExplorerPage.h"
#include "FilePreviewPage.h"
#include "SettingsPage.h"
#include "ForensicLogPage.h"
#include "StatusBarWidget.h"
#include "ThemeManager.h"
#include "../core/Logger.h"
#include "../core/AppConfig.h"

#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QFrame>
#include <QIcon>
#include <QApplication>
#include <QMessageBox>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_diskManager(std::make_shared<DiskManager>())
{
    setWindowTitle("RecoveryToo — Professional Linux Disk Recovery");
    setMinimumSize(1280, 800);
    resize(1440, 900);

    setupUi();
    setupMenuBar();
    setupSidebar();
    setupPages();
    setupStatusBar();
    connectSignals();

    // Connect logger to status bar
    connect(&Logger::instance(), &Logger::logMessage,
            this, [this](const LogEntry& entry) {
                if (m_statusBar && entry.level >= LogLevel::INFO)
                    m_statusBar->setMessage(entry.message);
            }, Qt::QueuedConnection);

    LOG_INFO("MainWindow initialized");
    navigateTo(0);  // Start on dashboard
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUi()
{
    QWidget* central = new QWidget(this);
    setCentralWidget(central);

    QHBoxLayout* mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // Sidebar
    m_sidebar = new QListWidget(this);
    m_sidebar->setFixedWidth(200);
    m_sidebar->setObjectName("sidebar");

    // Page stack
    m_stack = new QStackedWidget(this);

    mainLayout->addWidget(m_sidebar);

    // Vertical separator
    QFrame* sep = new QFrame(this);
    sep->setFrameShape(QFrame::VLine);
    sep->setStyleSheet("color: #30363D;");
    mainLayout->addWidget(sep);

    mainLayout->addWidget(m_stack, 1);
}

void MainWindow::setupMenuBar()
{
    QMenuBar* mb = menuBar();

    // File menu
    QMenu* fileMenu = mb->addMenu("&File");
    fileMenu->addAction("&Open Disk Image...", this, [this]() {
        // TODO: open .img/.dd file
    });
    fileMenu->addSeparator();
    fileMenu->addAction("E&xit", QKeySequence::Quit, qApp, &QApplication::quit);

    // View menu
    QMenu* viewMenu = mb->addMenu("&View");
    viewMenu->addAction("&Dashboard",          this, [this]() { navigateTo(0); });
    viewMenu->addAction("&Device Selection",   this, [this]() { navigateTo(1); });
    viewMenu->addAction("&Scan Monitor",       this, [this]() { navigateTo(3); });
    viewMenu->addAction("&Recovery Explorer",  this, [this]() { navigateTo(4); });
    viewMenu->addAction("&Forensic Logs",      this, [this]() { navigateTo(7); });

    // Tools menu
    QMenu* toolsMenu = mb->addMenu("&Tools");
    toolsMenu->addAction("&Settings",          this, [this]() { navigateTo(6); });
    toolsMenu->addAction("&Hex Viewer",        this, [this]() { navigateTo(5); });

    // Help menu
    QMenu* helpMenu = mb->addMenu("&Help");
    helpMenu->addAction("&About", this, [this]() {
        QMessageBox::about(this, "About RecoveryToo",
            "<h2>RecoveryToo v1.0.0</h2>"
            "<p>Professional Linux Disk Recovery Tool</p>"
            "<p>Built with C++20 + Qt6</p>"
            "<p><b>WARNING:</b> Always run as root for raw disk access.</p>");
    });
}

void MainWindow::setupSidebar()
{
    struct NavItem { QString icon; QString label; };
    const QList<NavItem> items = {
        {"⬛", "Dashboard"},
        {"💾", "Device Selection"},
        {"⚙", "Scan Config"},
        {"📡", "Scan Monitor"},
        {"📂", "Recovery Explorer"},
        {"👁", "File Preview"},
        {"🔧", "Settings"},
        {"📋", "Forensic Logs"},
    };

    for (const NavItem& item : items) {
        QListWidgetItem* li = new QListWidgetItem(
            QString("  %1  %2").arg(item.icon, item.label));
        li->setSizeHint(QSize(200, 44));
        m_sidebar->addItem(li);
    }

    // Header label above sidebar
    QLabel* appLabel = new QLabel("🔍 RecoveryToo");
    appLabel->setStyleSheet(
        "background-color: #161B22;"
        "color: #00FF88;"
        "font-size: 15px;"
        "font-weight: bold;"
        "padding: 16px;"
        "border-bottom: 1px solid #30363D;");
    appLabel->setAlignment(Qt::AlignCenter);

    // Insert header into sidebar's parent layout
    QWidget* sidebarContainer = new QWidget(this);
    QVBoxLayout* sl = new QVBoxLayout(sidebarContainer);
    sl->setContentsMargins(0, 0, 0, 0);
    sl->setSpacing(0);
    sl->addWidget(appLabel);
    sl->addWidget(m_sidebar);

    // Replace sidebar in main layout
    QHBoxLayout* mainLayout = qobject_cast<QHBoxLayout*>(centralWidget()->layout());
    mainLayout->insertWidget(0, sidebarContainer);
    mainLayout->removeWidget(m_sidebar);
    sidebarContainer->setFixedWidth(200);
}

void MainWindow::setupPages()
{
    m_dashboardPage   = new DashboardPage(m_diskManager.get(), this);
    m_devicePage      = new DeviceSelectionPage(m_diskManager.get(), this);
    m_scanConfigPage  = new ScanConfigPage(this);
    m_scanMonitorPage = new ScanMonitorPage(m_diskManager.get(), this);
    m_explorerPage    = new RecoveryExplorerPage(this);
    m_previewPage     = new FilePreviewPage(this);
    m_settingsPage    = new SettingsPage(this);
    m_logPage         = new ForensicLogPage(this);

    m_stack->addWidget(m_dashboardPage);    // 0
    m_stack->addWidget(m_devicePage);       // 1
    m_stack->addWidget(m_scanConfigPage);   // 2
    m_stack->addWidget(m_scanMonitorPage);  // 3
    m_stack->addWidget(m_explorerPage);     // 4
    m_stack->addWidget(m_previewPage);      // 5
    m_stack->addWidget(m_settingsPage);     // 6
    m_stack->addWidget(m_logPage);          // 7
}

void MainWindow::setupStatusBar()
{
    m_statusBar = new StatusBarWidget(this);
    setStatusBar(m_statusBar);
}

void MainWindow::connectSignals()
{
    connect(m_sidebar, &QListWidget::currentRowChanged,
            this, &MainWindow::navigateTo);

    // Device selected → update scan config
    connect(m_devicePage, &DeviceSelectionPage::deviceSelected,
            m_scanConfigPage, &ScanConfigPage::setDevice);

    // Scan started → switch to monitor page AND actually start the scan
    connect(m_scanConfigPage, &ScanConfigPage::scanStarted,
            this, [this]() {
                ScanSession session = m_scanConfigPage->buildSession();
                navigateTo(3);
                m_scanMonitorPage->startScan(session);
            });

    // File found → add to explorer
    connect(m_scanMonitorPage, &ScanMonitorPage::fileFound,
            m_explorerPage, &RecoveryExplorerPage::addFile);

    // Double-click in explorer → navigate to preview page and show file
    connect(m_explorerPage, &RecoveryExplorerPage::filePreviewRequested,
            this, [this](const QString& path) {
                m_previewPage->previewFile(path);
                navigateTo(5);  // File Preview page
            });

    // "New Scan" button → go back to Scan Config
    connect(m_scanMonitorPage, &ScanMonitorPage::requestNavigateTo,
            this, &MainWindow::navigateTo);
}

void MainWindow::navigateTo(int pageIndex)
{
    if (pageIndex < 0 || pageIndex >= m_stack->count()) return;
    m_stack->setCurrentIndex(pageIndex);
    m_sidebar->setCurrentRow(pageIndex);
}
