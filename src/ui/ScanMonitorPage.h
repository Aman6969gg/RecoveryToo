#pragma once
#include <QWidget>
#include <QProgressBar>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTimer>
#include <QMutex>
#include <QStringList>
#include "../disk/DiskManager.h"
#include "../workers/ScanWorker.h"
#include "../models/RecoveredFileModel.h"

class ScanMonitorPage : public QWidget {
    Q_OBJECT
public:
    explicit ScanMonitorPage(DiskManager* disk, QWidget* parent = nullptr);
    void startScan(const ScanSession& session);

signals:
    void fileFound(const RecoveredFileEntry& entry);
    void requestNavigateTo(int pageIndex);

private slots:
    void onFileFound(const QString& path, const QString& type, qint64 size);
    void onProgress(int percent, qint64 done, qint64 total);
    void onFinished(int count, bool wasCancelled);
    void onStatusMessage(const QString& msg);
    void onPauseClicked();
    void onCancelClicked();
    void flushLogBuffer();   // called by timer at 10 Hz

private:
    void setupUi();
    void setupLogTimer();

    DiskManager*    m_disk;
    ScanWorker*     m_worker{nullptr};
    QProgressBar*   m_progressBar;
    QLabel*         m_statusLabel;
    QLabel*         m_statsLabel;
    QPlainTextEdit* m_logView;
    QPushButton*    m_pauseBtn;
    QPushButton*    m_cancelBtn;
    QPushButton*    m_newScanBtn;
    QTimer*         m_logFlushTimer{nullptr};

    // Log buffer — worker threads append here, UI timer flushes at 10 Hz
    QMutex          m_logMutex;
    QStringList     m_logBuffer;

    int             m_filesFound{0};
    bool            m_paused{false};
};
