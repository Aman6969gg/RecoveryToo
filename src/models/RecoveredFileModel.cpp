#include "RecoveredFileModel.h"
#include "../utils/FormatUtils.h"
#include <QColor>

RecoveredFileModel::RecoveredFileModel(QObject* parent)
    : QAbstractTableModel(parent) {}

int RecoveredFileModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) return 0;
    return m_entries.size();
}

int RecoveredFileModel::columnCount(const QModelIndex& parent) const
{
    if (parent.isValid()) return 0;
    return ColCount;
}

QVariant RecoveredFileModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_entries.size())
        return {};

    const RecoveredFileEntry& e = m_entries[index.row()];

    // ── Checkbox column ───────────────────────────────────────────────────────
    if (index.column() == ColSelect) {
        if (role == Qt::CheckStateRole)
            return e.selected ? Qt::Checked : Qt::Unchecked;
        if (role == Qt::TextAlignmentRole)
            return QVariant(Qt::AlignCenter);
        return {};
    }

    // ── Display data ──────────────────────────────────────────────────────────
    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case ColName:       return e.name;
        case ColType:       return e.type;
        case ColExtension:  return e.extension.toUpper();
        case ColSize:       return FormatUtils::formatSize(e.size);
        case ColConfidence: return QString("%1%").arg(static_cast<int>(e.confidence * 100));
        case ColDeletedAt:  return e.deletedAt;
        case ColPath:       return e.path;
        }
    }

    if (role == Qt::TextAlignmentRole) {
        if (index.column() == ColSize || index.column() == ColConfidence)
            return QVariant(Qt::AlignRight | Qt::AlignVCenter);
        return QVariant(Qt::AlignLeft | Qt::AlignVCenter);
    }

    // ── Colour-code by type ───────────────────────────────────────────────────
    if (role == Qt::ForegroundRole) {
        if (e.type == "EXT4")   return QColor("#00FF88");
        if (e.type == "Carved") return QColor("#58A6FF");
    }

    // ── Tooltip ───────────────────────────────────────────────────────────────
    if (role == Qt::ToolTipRole) {
        return QString("File: %1\nType: %2\nSize: %3\nConfidence: %4%\nPath: %5\nSHA256: %6")
            .arg(e.name, e.type, FormatUtils::formatSize(e.size))
            .arg(static_cast<int>(e.confidence * 100))
            .arg(e.path, e.sha256.isEmpty() ? "N/A" : e.sha256);
    }

    return {};
}

QVariant RecoveredFileModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return {};

    switch (section) {
    case ColSelect:     return "✓";
    case ColName:       return "Name";
    case ColType:       return "Method";
    case ColExtension:  return "Type";
    case ColSize:       return "Size";
    case ColConfidence: return "Confidence";
    case ColDeletedAt:  return "Deleted At";
    case ColPath:       return "Recovered Path";
    }
    return {};
}

bool RecoveredFileModel::setData(const QModelIndex& index, const QVariant& value, int role)
{
    if (!index.isValid() || index.row() >= m_entries.size())
        return false;

    if (index.column() == ColSelect && role == Qt::CheckStateRole) {
        m_entries[index.row()].selected = (value.toInt() == Qt::Checked);
        emit dataChanged(index, index, {Qt::CheckStateRole});
        emit selectionChanged(selectedCount(), m_entries.size());
        return true;
    }
    return false;
}

Qt::ItemFlags RecoveredFileModel::flags(const QModelIndex& index) const
{
    if (!index.isValid()) return Qt::NoItemFlags;
    Qt::ItemFlags f = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
    if (index.column() == ColSelect)
        f |= Qt::ItemIsUserCheckable;
    return f;
}

void RecoveredFileModel::addFile(const RecoveredFileEntry& entry)
{
    beginInsertRows({}, m_entries.size(), m_entries.size());
    m_entries.append(entry);
    endInsertRows();
    emit selectionChanged(selectedCount(), m_entries.size());
}

void RecoveredFileModel::clear()
{
    beginResetModel();
    m_entries.clear();
    endResetModel();
    emit selectionChanged(0, 0);
}

void RecoveredFileModel::selectAll()
{
    for (auto& e : m_entries) e.selected = true;
    if (!m_entries.isEmpty())
        emit dataChanged(index(0, ColSelect), index(m_entries.size()-1, ColSelect),
                         {Qt::CheckStateRole});
    emit selectionChanged(m_entries.size(), m_entries.size());
}

void RecoveredFileModel::selectNone()
{
    for (auto& e : m_entries) e.selected = false;
    if (!m_entries.isEmpty())
        emit dataChanged(index(0, ColSelect), index(m_entries.size()-1, ColSelect),
                         {Qt::CheckStateRole});
    emit selectionChanged(0, m_entries.size());
}

void RecoveredFileModel::selectByExtension(const QString& ext)
{
    for (auto& e : m_entries)
        e.selected = (e.extension.toLower() == ext.toLower());
    if (!m_entries.isEmpty())
        emit dataChanged(index(0, ColSelect), index(m_entries.size()-1, ColSelect),
                         {Qt::CheckStateRole});
    emit selectionChanged(selectedCount(), m_entries.size());
}

void RecoveredFileModel::invertSelection()
{
    for (auto& e : m_entries) e.selected = !e.selected;
    if (!m_entries.isEmpty())
        emit dataChanged(index(0, ColSelect), index(m_entries.size()-1, ColSelect),
                         {Qt::CheckStateRole});
    emit selectionChanged(selectedCount(), m_entries.size());
}

QVector<RecoveredFileEntry> RecoveredFileModel::selectedEntries() const
{
    QVector<RecoveredFileEntry> result;
    for (const auto& e : m_entries)
        if (e.selected) result.append(e);
    return result;
}

int RecoveredFileModel::selectedCount() const
{
    int n = 0;
    for (const auto& e : m_entries) if (e.selected) ++n;
    return n;
}
