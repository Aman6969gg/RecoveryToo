#pragma once

#include "FileSignature.h"
#include <QVector>
#include <QMap>

// ─────────────────────────────────────────────────────────────────────────────
// SignatureDatabase — registry of all known file type signatures
//
// Extensible: call registerSignature() to add custom types at runtime.
// Built-in signatures cover all required file types from the spec.
// ─────────────────────────────────────────────────────────────────────────────

class SignatureDatabase
{
public:
    static SignatureDatabase& instance();

    SignatureDatabase(const SignatureDatabase&)            = delete;
    SignatureDatabase& operator=(const SignatureDatabase&) = delete;

    const QVector<FileSignature>& signatures() const { return m_signatures; }

    // Find signatures whose header matches the given bytes
    QVector<const FileSignature*> match(const QByteArray& bytes) const;

    void registerSignature(const FileSignature& sig);

private:
    SignatureDatabase();
    void loadBuiltins();

    QVector<FileSignature> m_signatures;
};
