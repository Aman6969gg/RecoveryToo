#pragma once
#include <QObject>
#include <QString>
#include "CarvingEngine.h"
#include "../disk/DiskManager.h"

// FileCarver — writes a carved file from disk to the output directory
class FileCarver : public QObject
{
    Q_OBJECT
public:
    explicit FileCarver(DiskManager* disk, QObject* parent = nullptr);
    bool carveToFile(const CarvedFile& file, const QString& outputDir);
signals:
    void carved(const QString& outputPath);
    void error(const QString& message);
private:
    DiskManager* m_disk;
};
