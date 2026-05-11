#include "SignatureDatabase.h"

// ─────────────────────────────────────────────────────────────────────────────
// SignatureDatabase — built-in file type signatures
//
// Header bytes are the minimum needed to uniquely identify a file type.
// Footer bytes allow precise end-of-file detection (critical for JPEG, PDF).
// maxSize is a conservative upper bound to prevent runaway carving.
// ─────────────────────────────────────────────────────────────────────────────

SignatureDatabase& SignatureDatabase::instance()
{
    static SignatureDatabase inst;
    return inst;
}

SignatureDatabase::SignatureDatabase()
{
    loadBuiltins();
}

void SignatureDatabase::loadBuiltins()
{
    // ── Images ────────────────────────────────────────────────────────────────

    // JPEG: FF D8 FF ... FF D9
    m_signatures.push_back({
        "JPEG Image", "jpg", "image/jpeg",
        QByteArray("\xFF\xD8\xFF", 3),
        0,
        QByteArray("\xFF\xD9", 2),
        20 * 1024 * 1024   // 20 MB max
    });

    // PNG: 89 50 4E 47 0D 0A 1A 0A
    m_signatures.push_back({
        "PNG Image", "png", "image/png",
        QByteArray("\x89\x50\x4E\x47\x0D\x0A\x1A\x0A", 8),
        0,
        QByteArray("\x49\x45\x4E\x44\xAE\x42\x60\x82", 8),  // IEND chunk
        20 * 1024 * 1024
    });

    // WebP: RIFF????WEBP
    m_signatures.push_back({
        "WebP Image", "webp", "image/webp",
        QByteArray("RIFF", 4),
        0,
        {},
        10 * 1024 * 1024,
        [](const QByteArray& h) -> bool {
            return h.size() >= 12 && h.mid(8, 4) == "WEBP";
        }
    });

    // ── Documents ─────────────────────────────────────────────────────────────

    // PDF: %PDF
    m_signatures.push_back({
        "PDF Document", "pdf", "application/pdf",
        QByteArray("%PDF", 4),
        0,
        QByteArray("%%EOF", 5),
        100 * 1024 * 1024  // 100 MB
    });

    // ZIP (also DOCX, XLSX, PPTX): PK\x03\x04
    m_signatures.push_back({
        "ZIP Archive", "zip", "application/zip",
        QByteArray("PK\x03\x04", 4),
        0,
        QByteArray("PK\x05\x06", 4),
        500 * 1024 * 1024  // 500 MB
    });

    // DOCX (Office Open XML — ZIP with specific content)
    m_signatures.push_back({
        "DOCX Document", "docx", "application/vnd.openxmlformats-officedocument.wordprocessingml.document",
        QByteArray("PK\x03\x04", 4),
        0,
        {},
        100 * 1024 * 1024,
        [](const QByteArray& h) -> bool {
            // DOCX has [Content_Types].xml as first entry
            return h.size() >= 30 && h.contains("[Content_Types]");
        }
    });

    // ── Archives ──────────────────────────────────────────────────────────────

    // RAR: Rar!
    m_signatures.push_back({
        "RAR Archive", "rar", "application/x-rar-compressed",
        QByteArray("Rar!\x1A\x07", 6),
        0,
        {},
        500 * 1024 * 1024
    });

    // 7-Zip: 7z\xBC\xAF\x27\x1C
    m_signatures.push_back({
        "7-Zip Archive", "7z", "application/x-7z-compressed",
        QByteArray("\x37\x7A\xBC\xAF\x27\x1C", 6),
        0,
        {},
        500 * 1024 * 1024
    });

    // ── Media ─────────────────────────────────────────────────────────────────

    // MP4 / MOV: ftyp box at offset 4
    m_signatures.push_back({
        "MP4 Video", "mp4", "video/mp4",
        QByteArray("ftyp", 4),
        4,   // header at offset 4
        {},
        4LL * 1024 * 1024 * 1024  // 4 GB
    });

    // MKV: EBML header 1A 45 DF A3
    m_signatures.push_back({
        "MKV Video", "mkv", "video/x-matroska",
        QByteArray("\x1A\x45\xDF\xA3", 4),
        0,
        {},
        4LL * 1024 * 1024 * 1024
    });

    // MP3: ID3 tag or sync word FF Fx
    m_signatures.push_back({
        "MP3 Audio", "mp3", "audio/mpeg",
        QByteArray("ID3", 3),
        0,
        {},
        50 * 1024 * 1024
    });

    // WAV: RIFF????WAVE
    m_signatures.push_back({
        "WAV Audio", "wav", "audio/wav",
        QByteArray("RIFF", 4),
        0,
        {},
        500 * 1024 * 1024,
        [](const QByteArray& h) -> bool {
            return h.size() >= 12 && h.mid(8, 4) == "WAVE";
        }
    });

    // ── Linux Binaries ────────────────────────────────────────────────────────

    // ELF: \x7FELF
    m_signatures.push_back({
        "ELF Binary", "elf", "application/x-elf",
        QByteArray("\x7F\x45\x4C\x46", 4),
        0,
        {},
        200 * 1024 * 1024
    });

    // ── Text ──────────────────────────────────────────────────────────────────

    // Plain text (UTF-8 BOM or printable ASCII start)
    // We don't carve plain text by default — too many false positives
}

void SignatureDatabase::registerSignature(const FileSignature& sig)
{
    m_signatures.push_back(sig);
}

QVector<const FileSignature*> SignatureDatabase::match(const QByteArray& bytes) const
{
    QVector<const FileSignature*> matches;
    for (const FileSignature& sig : m_signatures) {
        int offset = sig.headerOffset;
        if (bytes.size() < offset + sig.header.size())
            continue;
        if (bytes.mid(offset, sig.header.size()) == sig.header) {
            // Run optional validator
            if (!sig.validator || sig.validator(bytes))
                matches.append(&sig);
        }
    }
    return matches;
}
