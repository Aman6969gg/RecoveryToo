#pragma once

#include <QAbstractTableModel>
#include <QVector>
#include <QSet>

// ─────────────────────────────────────────────────────────────────────────────
// RecoveredFileModel — Qt table model for the recovery explorer
//
// Column 0 is a checkbox column — the user ticks which files to recover.
// ─────────────────────────────────────────────────────────────────────────────

struct RecoveredFileEntry {
    QString name;
    QString type;           // "EXT4" or "Carved"
    QString extension;
    qint64  size{0};
    QString path;           // full path on disk where the file was written
    double  confidence{0.0};
    QString sha256;
    QString deletedAt;      // formatted timestamp
    bool    selected{true}; // user wants to recover this file
};

class RecoveredFileModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column {
        ColSelect = 0,  // checkbox
        ColName,
        ColType,
        ColExtension,
        ColSize,
        ColConfidence,
        ColDeletedAt,
        ColPath,
        ColCount
    };

    explicit RecoveredFileModel(QObject* parent = nullptr);

    int      rowCount   (const QModelIndex& parent = {}) const override;
    int      columnCount(const QModelIndex& parent = {}) const override;
    QVariant data       (const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData (int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    bool     setData    (const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;
    Qt::ItemFlags flags (const QModelIndex& index) const override;

    void addFile(const RecoveredFileEntry& entry);
    void clear();

    // Selection helpers
    void selectAll();
    void selectNone();
    void selectByExtension(const QString& ext);
    void invertSelection();

    QVector<RecoveredFileEntry> selectedEntries() const;
    int selectedCount() const;

    const RecoveredFileEntry& entry(int row) const { return m_entries[row]; }

signals:
    void selectionChanged(int selectedCount, int totalCount);

private:
    QVector<RecoveredFileEntry> m_entries;
};
