#include "HexUtils.h"

QString HexUtils::hexDump(const QByteArray& data, qint64 baseOffset)
{
    QString result;
    const int bytesPerRow = 16;
    for (int i = 0; i < data.size(); i += bytesPerRow) {
        // Offset
        result += QString("%1  ").arg(baseOffset + i, 8, 16, QChar('0'));
        // Hex bytes
        for (int j = 0; j < bytesPerRow; j++) {
            if (i + j < data.size())
                result += QString("%1 ").arg(static_cast<unsigned char>(data[i+j]), 2, 16, QChar('0'));
            else
                result += "   ";
            if (j == 7) result += " ";
        }
        result += " |";
        // ASCII
        for (int j = 0; j < bytesPerRow && i + j < data.size(); j++) {
            char c = data[i + j];
            result += (c >= 0x20 && c < 0x7F) ? c : '.';
        }
        result += "|\n";
    }
    return result;
}

QString HexUtils::toHexString(const QByteArray& data)
{
    return data.toHex(' ');
}
