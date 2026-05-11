#include "ForensicLogPage.h"
#include "../core/Logger.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QHeaderView>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>

ForensicLogPage::ForensicLogPage(QWidget* parent) : QWidget(parent) { setupUi(); }

void ForensicLogPage::setupUi()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(12);

    QLabel* title = new QLabel("📋  Forensic Logs", this);
    title->setStyleSheet("font-size: 20px; font-weight: bold; color: #58A6FF;");
    layout->addWidget(title);

    QHBoxLayout* ctrlLayout = new QHBoxLayout();
    m_countLabel = new QLabel("0 entries", this);
    m_countLabel->setStyleSheet("color: #00FF88;");

    QPushButton* exportBtn = new QPushButton("📤  Export Log", this);
    QPushButton* clearBtn  = new QPushButton("🗑  Clear",      this);
    clearBtn->setObjectName("btnDanger");

    connect(exportBtn, &QPushButton::clicked, this, [this]() {
        QString path = QFileDialog::getSaveFileName(this, "Export Log",
                                                     "forensic_log.csv", "CSV (*.csv)");
        if (path.isEmpty()) return;
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return;
        QTextStream ts(&f);
        ts << "Timestamp,Level,Category,Thread,Message\n";
        for (int r = 0; r < m_table->rowCount(); r++) {
            ts << m_table->item(r,0)->text() << ","
               << m_table->item(r,1)->text() << ","
               << m_table->item(r,2)->text() << ","
               << m_table->item(r,3)->text() << ","
               << "\"" << m_table->item(r,4)->text().replace('"',"\"\"") << "\"\n";
        }
    });

    connect(clearBtn, &QPushButton::clicked, this, [this]() {
        m_table->setRowCount(0);
        m_countLabel->setText("0 entries");
    });

    ctrlLayout->addWidget(m_countLabel);
    ctrlLayout->addStretch();
    ctrlLayout->addWidget(exportBtn);
    ctrlLayout->addWidget(clearBtn);
    layout->addLayout(ctrlLayout);

    m_table = new QTableWidget(0, 5, this);
    m_table->setHorizontalHeaderLabels({"Timestamp", "Level", "Category", "Thread", "Message"});
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->setAlternatingRowColors(true);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->verticalHeader()->hide();
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(m_table, 1);

    // Subscribe to logger
    connect(&Logger::instance(), &Logger::logMessage,
            this, &ForensicLogPage::onLogMessage, Qt::QueuedConnection);

    // Load existing entries
    for (const LogEntry& e : Logger::instance().recentEntries(200))
        onLogMessage(e);
}

void ForensicLogPage::onLogMessage(const LogEntry& entry)
{
    int row = m_table->rowCount();
    m_table->insertRow(row);

    auto makeItem = [](const QString& text) {
        QTableWidgetItem* item = new QTableWidgetItem(text);
        item->setFlags(item->flags() & ~Qt::ItemIsEditable);
        return item;
    };

    m_table->setItem(row, 0, makeItem(entry.timestamp.toString("HH:mm:ss.zzz")));
    m_table->setItem(row, 1, makeItem([&]() -> QString {
        switch (entry.level) {
        case LogLevel::DEBUG:    return "DEBUG";
        case LogLevel::INFO:     return "INFO";
        case LogLevel::WARN:     return "WARN";
        case LogLevel::ERROR:    return "ERROR";
        case LogLevel::FORENSIC: return "FORENSIC";
        } return "?";
    }()));
    m_table->setItem(row, 2, makeItem(entry.category));
    m_table->setItem(row, 3, makeItem(entry.threadId));
    m_table->setItem(row, 4, makeItem(entry.message));

    // Color-code by level
    QColor rowColor;
    switch (entry.level) {
    case LogLevel::FORENSIC: rowColor = QColor("#1A2A1A"); break;
    case LogLevel::ERROR:    rowColor = QColor("#2A1A1A"); break;
    case LogLevel::WARN:     rowColor = QColor("#2A2A1A"); break;
    default:                 rowColor = QColor();          break;
    }
    if (rowColor.isValid()) {
        for (int c = 0; c < 5; c++)
            if (m_table->item(row, c))
                m_table->item(row, c)->setBackground(rowColor);
    }

    m_table->scrollToBottom();
    m_countLabel->setText(QString("%1 entries").arg(m_table->rowCount()));
}
