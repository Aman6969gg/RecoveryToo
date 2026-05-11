#pragma once
#include <QObject>
#include "../disk/DiskManager.h"
#include "SuperblockParser.h"

class JournalAnalyzer : public QObject {
    Q_OBJECT
public:
    explicit JournalAnalyzer(DiskManager* disk, QObject* parent = nullptr);
    void analyze(const ParsedSuperblock& sb);
private:
    DiskManager* m_disk;
};
