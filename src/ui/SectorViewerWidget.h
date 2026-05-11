#pragma once
#include "HexViewerWidget.h"
// SectorViewerWidget is an alias for HexViewerWidget with sector-centric navigation
class SectorViewerWidget : public HexViewerWidget {
    Q_OBJECT
public:
    explicit SectorViewerWidget(DiskManager* disk = nullptr, QWidget* parent = nullptr)
        : HexViewerWidget(disk, parent) {}
};
