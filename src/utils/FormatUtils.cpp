#include "FormatUtils.h"
#include <QDateTime>

QString FormatUtils::formatSize(qint64 bytes)
{
    if (bytes < 0) return "?";
    constexpr qint64 KB = 1024, MB = 1024*1024, GB = 1024LL*1024*1024;
    if (bytes >= GB) return QString("%1 GB").arg(bytes / GB);
    if (bytes >= MB) return QString("%1 MB").arg(bytes / MB);
    if (bytes >= KB) return QString("%1 KB").arg(bytes / KB);
    return QString("%1 B").arg(bytes);
}

QString FormatUtils::formatTimestamp(uint32_t unixTime)
{
    if (unixTime == 0) return "N/A";
    return QDateTime::fromSecsSinceEpoch(unixTime).toString("yyyy-MM-dd HH:mm:ss");
}

QString FormatUtils::formatHex(const QByteArray& data, int maxBytes)
{
    QString result;
    int count = qMin(data.size(), maxBytes);
    for (int i = 0; i < count; i++) {
        result += QString("%1 ").arg(static_cast<unsigned char>(data[i]), 2, 16, QChar('0'));
    }
    return result.trimmed();
}
