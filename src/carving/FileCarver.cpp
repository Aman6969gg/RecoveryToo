#include "FileCarver.h"
#include "Logger.h"
#include <QFile>
#include <QDir>

FileCarver::FileCarver(DiskManager* disk, QObject* parent)
    : QObject(parent), m_disk(disk) {}

bool FileCarver::carveToFile(const CarvedFile& file, const QString& outputDir)
{
    QDir().mkpath(outputDir);

    const QString filename = QString("%1/carved_%2.%3")
                                 .arg(outputDir)
                                 .arg(file.startOffset)
                                 .arg(file.extension);

    QFile out(filename);
    if (!out.open(QIODevice::WriteOnly)) {
        emit error(QString("Cannot create %1").arg(filename));
        return false;
    }

    // Write in 1 MB chunks to avoid huge memory allocation
    constexpr qint64 writeChunk = 1024 * 1024;
    qint64 remaining = file.size;
    qint64 pos       = file.startOffset;

    while (remaining > 0) {
        qint64 toRead = qMin(writeChunk, remaining);
        QByteArray data = m_disk->readBytes(pos, toRead);
        if (data.isEmpty()) break;
        out.write(data);
        pos       += data.size();
        remaining -= data.size();
    }

    out.close();
    LOG_INFO_CAT("CARVE", QString("Carved: %1 (%2 bytes)").arg(filename).arg(file.size));
    emit carved(filename);
    return true;
}
