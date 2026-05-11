#include "PathUtils.h"
#include <QFile>
#include <QFileInfo>

QString PathUtils::sanitizeFilename(const QString& name)
{
    QString result = name;
    // Remove characters unsafe for filenames
    static const QString forbidden = R"(/\:*?"<>|)";
    for (QChar c : forbidden)
        result.remove(c);
    return result.isEmpty() ? "unnamed" : result;
}

QString PathUtils::ensureUnique(const QString& path)
{
    if (!QFile::exists(path)) return path;
    QFileInfo fi(path);
    QString base = fi.path() + "/" + fi.baseName();
    QString ext  = fi.suffix().isEmpty() ? "" : "." + fi.suffix();
    int n = 1;
    QString candidate;
    do {
        candidate = QString("%1_%2%3").arg(base).arg(n++).arg(ext);
    } while (QFile::exists(candidate));
    return candidate;
}

QString PathUtils::extensionFromMime(const QString& mime)
{
    static const QMap<QString, QString> map = {
        {"image/jpeg",       "jpg"},
        {"image/png",        "png"},
        {"image/webp",       "webp"},
        {"application/pdf",  "pdf"},
        {"application/zip",  "zip"},
        {"video/mp4",        "mp4"},
        {"video/x-matroska", "mkv"},
        {"audio/mpeg",       "mp3"},
        {"audio/wav",        "wav"},
        {"application/x-elf","elf"},
    };
    return map.value(mime, "bin");
}
