#pragma once
#include <QString>
#include <QByteArray>

class HashVerifier {
public:
    static QString sha256File(const QString& path);
    static QString sha256Data(const QByteArray& data);
};
