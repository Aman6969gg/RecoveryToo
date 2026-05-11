#pragma once
#include <QString>

class FormatUtils {
public:
    static QString formatSize(qint64 bytes);
    static QString formatTimestamp(uint32_t unixTime);
    static QString formatHex(const QByteArray& data, int maxBytes = 16);
};
