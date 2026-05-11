#pragma once
#include <QWidget>
#include <QTableWidget>
#include <QLabel>
#include "../core/Logger.h"

class ForensicLogPage : public QWidget {
    Q_OBJECT
public:
    explicit ForensicLogPage(QWidget* parent = nullptr);
private:
    void setupUi();
    void onLogMessage(const LogEntry& entry);
    QTableWidget* m_table;
    QLabel*       m_countLabel;
};
