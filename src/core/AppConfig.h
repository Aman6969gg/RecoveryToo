#pragma once

#include <QString>
#include <QSettings>
#include <memory>

// ─────────────────────────────────────────────────────────────────────────────
// AppConfig — persistent application settings via QSettings (INI backend)
//
// All recovery operations read their parameters from here so the UI and
// worker threads share a single source of truth.
// ─────────────────────────────────────────────────────────────────────────────

class AppConfig
{
public:
    static AppConfig& instance();

    AppConfig(const AppConfig&)            = delete;
    AppConfig& operator=(const AppConfig&) = delete;

    // ── Scan settings ─────────────────────────────────────────────────────────
    int     chunkSizeMB()       const;   // read chunk size in MB (default 4)
    int     threadCount()       const;   // worker thread count (default = CPU cores)
    bool    useDirectIO()       const;   // O_DIRECT flag (default false)
    bool    deepScan()          const;   // full carving pass (default true)
    bool    ext4Recovery()      const;   // EXT4 inode recovery (default true)

    // ── Output settings ───────────────────────────────────────────────────────
    QString outputDirectory()   const;   // where recovered files are saved
    QString logDirectory()      const;

    // ── UI settings ───────────────────────────────────────────────────────────
    QString theme()             const;   // "dark" | "light"
    bool    showHexViewer()     const;
    bool    showSectorViewer()  const;

    // ── Setters ───────────────────────────────────────────────────────────────
    void setChunkSizeMB     (int v);
    void setThreadCount     (int v);
    void setUseDirectIO     (bool v);
    void setDeepScan        (bool v);
    void setExt4Recovery    (bool v);
    void setOutputDirectory (const QString& v);
    void setLogDirectory    (const QString& v);
    void setTheme           (const QString& v);
    void setShowHexViewer   (bool v);
    void setShowSectorViewer(bool v);

    void sync();

private:
    AppConfig();
    std::unique_ptr<QSettings> m_settings;
};
