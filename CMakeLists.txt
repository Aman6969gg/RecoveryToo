cmake_minimum_required(VERSION 3.20)

project(RecoveryToo
    VERSION 1.0.0
    DESCRIPTION "Professional Linux Disk Recovery Tool"
    LANGUAGES CXX
)

# ─── C++20 ────────────────────────────────────────────────────────────────────
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ─── Qt Auto-tools ────────────────────────────────────────────────────────────
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# ─── Build type ───────────────────────────────────────────────────────────────
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# ─── Qt6 Packages ─────────────────────────────────────────────────────────────
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Widgets
    Concurrent
    Gui
    Network
)

# ─── Linux-only guard ─────────────────────────────────────────────────────────
if(NOT UNIX OR APPLE)
    message(FATAL_ERROR "RecoveryToo is Linux-only.")
endif()

# ─── Sources ──────────────────────────────────────────────────────────────────
set(SOURCES
    main.cpp

    # Core
    src/core/Logger.cpp
    src/core/AppConfig.cpp
    src/core/DriveInfo.cpp
    src/core/ScanSession.cpp

    # Linux low-level
    src/linux/DeviceEnumerator.cpp
    src/linux/SmartMonitor.cpp

    # Disk I/O
    src/disk/DiskManager.cpp
    src/disk/LinuxDiskReader.cpp
    src/disk/SectorBuffer.cpp

    # EXT filesystem parser
    src/extfs/Ext4Parser.cpp
    src/extfs/SuperblockParser.cpp
    src/extfs/InodeScanner.cpp
    src/extfs/GroupDescriptorParser.cpp
    src/extfs/JournalAnalyzer.cpp
    src/extfs/DirectoryReconstructor.cpp

    # File carving engine
    src/carving/CarvingEngine.cpp
    src/carving/SignatureDatabase.cpp
    src/carving/FileCarver.cpp
    src/carving/EntropyAnalyzer.cpp

    # Recovery
    src/recovery/RecoveryManager.cpp
    src/recovery/FileRebuilder.cpp
    src/recovery/HashVerifier.cpp

    # Workers (threaded jobs)
    src/workers/ScanWorker.cpp
    src/workers/CarvingWorker.cpp
    src/workers/RecoveryWorker.cpp

    # Models (Qt MVC)
    src/models/RecoveredFileModel.cpp
    src/models/PartitionTableModel.cpp
    src/models/DriveListModel.cpp

    # Utils
    src/utils/FormatUtils.cpp
    src/utils/HexUtils.cpp
    src/utils/PathUtils.cpp

    # UI
    src/ui/MainWindow.cpp
    src/ui/DashboardPage.cpp
    src/ui/DeviceSelectionPage.cpp
    src/ui/ScanConfigPage.cpp
    src/ui/ScanMonitorPage.cpp
    src/ui/RecoveryExplorerPage.cpp
    src/ui/FilePreviewPage.cpp
    src/ui/SettingsPage.cpp
    src/ui/ForensicLogPage.cpp
    src/ui/HexViewerWidget.cpp
    src/ui/SectorViewerWidget.cpp
    src/ui/StatusBarWidget.cpp
    src/ui/ThemeManager.cpp
)

set(HEADERS
    # Core
    src/core/Logger.h
    src/core/AppConfig.h
    src/core/DriveInfo.h
    src/core/ScanSession.h

    # Linux
    src/linux/DeviceEnumerator.h
    src/linux/SmartMonitor.h

    # Disk
    src/disk/IDiskReader.h
    src/disk/DiskManager.h
    src/disk/LinuxDiskReader.h
    src/disk/SectorBuffer.h

    # EXT
    src/extfs/Ext4Structures.h
    src/extfs/Ext4Parser.h
    src/extfs/SuperblockParser.h
    src/extfs/InodeScanner.h
    src/extfs/GroupDescriptorParser.h
    src/extfs/JournalAnalyzer.h
    src/extfs/DirectoryReconstructor.h

    # Carving
    src/carving/CarvingEngine.h
    src/carving/SignatureDatabase.h
    src/carving/FileCarver.h
    src/carving/EntropyAnalyzer.h
    src/carving/FileSignature.h

    # Recovery
    src/recovery/RecoveryManager.h
    src/recovery/FileRebuilder.h
    src/recovery/HashVerifier.h

    # Workers
    src/workers/ScanWorker.h
    src/workers/CarvingWorker.h
    src/workers/RecoveryWorker.h

    # Models
    src/models/RecoveredFileModel.h
    src/models/PartitionTableModel.h
    src/models/DriveListModel.h

    # Utils
    src/utils/FormatUtils.h
    src/utils/HexUtils.h
    src/utils/PathUtils.h

    # UI
    src/ui/MainWindow.h
    src/ui/DashboardPage.h
    src/ui/DeviceSelectionPage.h
    src/ui/ScanConfigPage.h
    src/ui/ScanMonitorPage.h
    src/ui/RecoveryExplorerPage.h
    src/ui/FilePreviewPage.h
    src/ui/SettingsPage.h
    src/ui/ForensicLogPage.h
    src/ui/HexViewerWidget.h
    src/ui/SectorViewerWidget.h
    src/ui/StatusBarWidget.h
    src/ui/ThemeManager.h
)

# ─── Resources ────────────────────────────────────────────────────────────────
set(RESOURCES
    resources/resources.qrc
)

# ─── Executable ───────────────────────────────────────────────────────────────
qt_add_executable(RecoveryToo
    ${SOURCES}
    ${HEADERS}
    ${RESOURCES}
)

# ─── Include Paths ────────────────────────────────────────────────────────────
target_include_directories(RecoveryToo PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core
    ${CMAKE_CURRENT_SOURCE_DIR}/src/linux
    ${CMAKE_CURRENT_SOURCE_DIR}/src/disk
    ${CMAKE_CURRENT_SOURCE_DIR}/src/extfs
    ${CMAKE_CURRENT_SOURCE_DIR}/src/carving
    ${CMAKE_CURRENT_SOURCE_DIR}/src/recovery
    ${CMAKE_CURRENT_SOURCE_DIR}/src/workers
    ${CMAKE_CURRENT_SOURCE_DIR}/src/models
    ${CMAKE_CURRENT_SOURCE_DIR}/src/utils
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui
)

# ─── Link Libraries ───────────────────────────────────────────────────────────
target_link_libraries(RecoveryToo PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::Concurrent
    Qt6::Gui
    Qt6::Network
)

# ─── Compiler Flags ───────────────────────────────────────────────────────────
target_compile_options(RecoveryToo PRIVATE
    -Wall -Wextra -Wpedantic
    -O2
    -fstack-protector-strong
)

# ─── Definitions ──────────────────────────────────────────────────────────────
target_compile_definitions(RecoveryToo PRIVATE
    APP_VERSION="${PROJECT_VERSION}"
    APP_NAME="${PROJECT_NAME}"
)

# ─── Install ──────────────────────────────────────────────────────────────────
include(GNUInstallDirs)
install(TARGETS RecoveryToo
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
