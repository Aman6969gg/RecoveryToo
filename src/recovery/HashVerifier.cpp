#include "HashVerifier.h"
#include <QCryptographicHash>
#include <QFile>

QString HashVerifier::sha256File(const QString& path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return "ERROR:cannot_open";

    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!hash.addData(&f))
        return "ERROR:hash_failed";

    return hash.result().toHex();
}

QString HashVerifier::sha256Data(const QByteArray& data)
{
    return QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex();
}
