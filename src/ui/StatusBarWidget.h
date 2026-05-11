#pragma once
#include <QStatusBar>
#include <QLabel>
#include <QProgressBar>

class StatusBarWidget : public QStatusBar {
    Q_OBJECT
public:
    explicit StatusBarWidget(QWidget* parent = nullptr);
    void setMessage(const QString& msg);
    void setProgress(int percent);
private:
    QLabel*       m_msgLabel;
    QProgressBar* m_progress;
    QLabel*       m_timeLabel;
};
