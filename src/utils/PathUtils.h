#pragma once
#include <QString>

class PathUtils {
public:
    static QString sanitizeFilename(const QString& name);
    static QString ensureUnique(const QString& path);
    static QString extensionFromMime(const QString& mime);
};
