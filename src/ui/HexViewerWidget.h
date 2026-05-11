#pragma once
#include <QWidget>
#include <QPlainTextEdit>
#include <QLineEdit>
#include <QLabel>
#include "../disk/DiskManager.h"

class HexViewerWidget : public QWidget {
    Q_OBJECT
public:
    explicit HexViewerWidget(DiskManager* disk = nullptr, QWidget* parent = nullptr);
    void setDisk(DiskManager* disk);
    void goToOffset(qint64 offset);
private:
    void setupUi();
    void loadSector(qint64 sectorNumber);
    DiskManager*    m_disk{nullptr};
    QPlainTextEdit* m_hexView;
    QLineEdit*      m_offsetEdit;
    QLabel*         m_infoLabel;
    qint64          m_currentSector{0};
};
