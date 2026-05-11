#pragma once
#include <QString>
#include <QByteArray>

class HexUtils {
public:
    // Format bytes as classic hex dump: "00000000  FF D8 FF E0  |....|\n"
    static QString hexDump(const QByteArray& data, qint64 baseOffset = 0);
    static QString toHexString(const QByteArray& data);
};
