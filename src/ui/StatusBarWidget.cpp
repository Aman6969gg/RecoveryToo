#include "StatusBarWidget.h"
#include <QTimer>
#include <QDateTime>

StatusBarWidget::StatusBarWidget(QWidget* parent) : QStatusBar(parent)
{
    m_msgLabel = new QLabel("Ready", this);
    m_msgLabel->setStyleSheet("color: #8B949E;");

    m_progress = new QProgressBar(this);
    m_progress->setRange(0, 100);
    m_progress->setValue(0);
    m_progress->setFixedWidth(150);
    m_progress->setFixedHeight(14);
    m_progress->setVisible(false);

    m_timeLabel = new QLabel(this);
    m_timeLabel->setStyleSheet("color: #484F58; font-size: 11px;");

    addWidget(m_msgLabel, 1);
    addPermanentWidget(m_progress);
    addPermanentWidget(m_timeLabel);

    // Update clock every second
    QTimer* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this]() {
        m_timeLabel->setText(QDateTime::currentDateTime().toString("HH:mm:ss"));
    });
    timer->start(1000);
}

void StatusBarWidget::setMessage(const QString& msg)
{
    m_msgLabel->setText(msg);
}

void StatusBarWidget::setProgress(int percent)
{
    m_progress->setVisible(percent > 0 && percent < 100);
    m_progress->setValue(percent);
}
