#pragma once
#include <QByteArray>

// ─────────────────────────────────────────────────────────────────────────────
// EntropyAnalyzer — Shannon entropy calculation for data blocks
//
// High entropy (>7.5 bits/byte) → encrypted or compressed data
// Low entropy  (<1.0 bits/byte) → sparse/zeroed regions
// Medium entropy (4-7 bits/byte) → typical file data
// ─────────────────────────────────────────────────────────────────────────────

class EntropyAnalyzer
{
public:
    // Returns Shannon entropy in bits per byte (0.0 - 8.0)
    static double calculate(const QByteArray& data);

    // Classify entropy
    static QString classify(double entropy);
};
