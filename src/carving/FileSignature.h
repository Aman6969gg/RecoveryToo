#pragma once

#include <QString>
#include <QByteArray>
#include <QVector>
#include <functional>

// ─────────────────────────────────────────────────────────────────────────────
// FileSignature — describes a file type's magic bytes for carving
//
// Each signature has:
//   header:      magic bytes at the start of the file
//   footer:      magic bytes at the end (optional — not all formats have one)
//   maxSize:     maximum expected file size (safety limit)
//   extension:   file extension string
//   mimeType:    MIME type string
//   validator:   optional function to validate a candidate (e.g. check JPEG SOF)
// ─────────────────────────────────────────────────────────────────────────────

using ValidatorFn = std::function<bool(const QByteArray& header)>;

struct FileSignature {
    QString     name;
    QString     extension;
    QString     mimeType;
    QByteArray  header;         // Magic bytes (header signature)
    int         headerOffset{0};// Offset within file where header appears
    QByteArray  footer;         // End-of-file marker (empty = size-based)
    qint64      maxSize{0};     // 0 = use default (50 MB)
    ValidatorFn validator{};    // Optional deep validation (nullptr = no validation)

    bool hasFooter() const { return !footer.isEmpty(); }
};
