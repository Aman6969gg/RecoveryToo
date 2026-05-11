#pragma once
#include <QWidget>
#include <QLabel>
#include "../disk/DiskManager.h"

class DashboardPage : public QWidget {
    Q_OBJECT
public:
    explicit DashboardPage(DiskManager* disk, QWidget* parent = nullptr);
private:
    void setupUi();
    QLabel* makeStatCard(const QString& title, const QString& value, const QString& color);
    DiskManager* m_disk;
};
