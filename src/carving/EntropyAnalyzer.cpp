#include "EntropyAnalyzer.h"
#include <QString>
#include <cmath>
#include <array>

double EntropyAnalyzer::calculate(const QByteArray& data)
{
    if (data.isEmpty()) return 0.0;

    std::array<int, 256> freq{};
    for (unsigned char c : data)
        ++freq[c];

    double entropy = 0.0;
    const double n = static_cast<double>(data.size());
    for (int count : freq) {
        if (count == 0) continue;
        double p = count / n;
        entropy -= p * std::log2(p);
    }
    return entropy;
}

QString EntropyAnalyzer::classify(double entropy)
{
    if (entropy < 1.0)  return "Sparse/Zeroed";
    if (entropy < 4.0)  return "Low (text/structured)";
    if (entropy < 6.5)  return "Medium (typical file)";
    if (entropy < 7.5)  return "High (compressed/media)";
    return "Very High (encrypted/compressed)";
}
