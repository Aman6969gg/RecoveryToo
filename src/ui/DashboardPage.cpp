#include "DashboardPage.h"
#include "ThemeManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFrame>
#include <QPushButton>
#include <QFont>

DashboardPage::DashboardPage(DiskManager* disk, QWidget* parent)
    : QWidget(parent), m_disk(disk)
{
    setupUi();
}

void DashboardPage::setupUi()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(32, 32, 32, 32);
    layout->setSpacing(24);

    // ── Header ────────────────────────────────────────────────────────────────
    QLabel* title = new QLabel("🔍  RecoveryToo", this);
    title->setStyleSheet("font-size: 28px; font-weight: bold; color: #00FF88;");

    QLabel* subtitle = new QLabel(
        "Professional Linux Disk Recovery Tool  |  Forensic Grade  |  Read-Only", this);
    subtitle->setStyleSheet("font-size: 13px; color: #8B949E;");

    layout->addWidget(title);
    layout->addWidget(subtitle);

    // ── Warning Banner ────────────────────────────────────────────────────────
    QFrame* warnFrame = new QFrame(this);
    warnFrame->setStyleSheet(
        "background-color: #2D1B00;"
        "border: 1px solid #F78166;"
        "border-radius: 8px;"
        "padding: 12px;");
    QHBoxLayout* wl = new QHBoxLayout(warnFrame);
    QLabel* warnIcon = new QLabel("⚠", warnFrame);
    warnIcon->setStyleSheet("font-size: 20px; color: #F78166;");
    QLabel* warnText = new QLabel(
        "<b>Root privileges required</b> for raw disk access.<br>"
        "Run with: <code>sudo ./RecoveryToo</code>  |  "
        "This tool operates in <b>read-only</b> mode — source disks are never modified.",
        warnFrame);
    warnText->setStyleSheet("color: #E6EDF3; font-size: 12px;");
    warnText->setWordWrap(true);
    wl->addWidget(warnIcon);
    wl->addWidget(warnText, 1);
    layout->addWidget(warnFrame);

    // ── Stat Cards ────────────────────────────────────────────────────────────
    QHBoxLayout* cardsLayout = new QHBoxLayout();
    cardsLayout->setSpacing(16);
    cardsLayout->addWidget(makeStatCard("Supported File Types", "18+",  "#58A6FF"));
    cardsLayout->addWidget(makeStatCard("Filesystems",          "EXT2/3/4, BTRFS, XFS", "#00FF88"));
    cardsLayout->addWidget(makeStatCard("Recovery Methods",     "Inode + Deep Carving", "#F78166"));
    cardsLayout->addWidget(makeStatCard("Platform",             "Linux Only",           "#8B949E"));
    layout->addLayout(cardsLayout);

    // ── Quick Start ───────────────────────────────────────────────────────────
    QFrame* quickFrame = new QFrame(this);
    quickFrame->setStyleSheet(
        "background-color: #161B22;"
        "border: 1px solid #30363D;"
        "border-radius: 8px;");
    QVBoxLayout* ql = new QVBoxLayout(quickFrame);
    ql->setContentsMargins(20, 16, 20, 16);

    QLabel* qTitle = new QLabel("Quick Start", quickFrame);
    qTitle->setStyleSheet("font-size: 16px; font-weight: bold; color: #58A6FF;");
    ql->addWidget(qTitle);

    const QStringList steps = {
        "1.  Select Device  →  Choose the disk or partition to recover from",
        "2.  Configure Scan  →  Select scan type (Quick / Deep / Full)",
        "3.  Start Scan  →  Monitor live progress and found files",
        "4.  Review Results  →  Browse recovered files in the explorer",
        "5.  Recover Files  →  Export to a safe output directory",
    };
    for (const QString& step : steps) {
        QLabel* sl = new QLabel(step, quickFrame);
        sl->setStyleSheet("color: #8B949E; padding: 4px 0;");
        ql->addWidget(sl);
    }
    layout->addWidget(quickFrame);

    layout->addStretch();
}

QLabel* DashboardPage::makeStatCard(const QString& title,
                                     const QString& value,
                                     const QString& color)
{
    QLabel* card = new QLabel(this);
    card->setStyleSheet(QString(
        "background-color: #161B22;"
        "border: 1px solid #30363D;"
        "border-top: 3px solid %1;"
        "border-radius: 8px;"
        "padding: 16px;").arg(color));
    card->setText(QString("<div style='color:%1;font-size:22px;font-weight:bold;'>%2</div>"
                           "<div style='color:#8B949E;font-size:11px;margin-top:4px;'>%3</div>")
                      .arg(color, value, title));
    card->setTextFormat(Qt::RichText);
    card->setMinimumWidth(180);
    return card;
}
