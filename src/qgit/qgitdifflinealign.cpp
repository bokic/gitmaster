// SPDX-License-Identifier: LGPL-3.0-or-later
#include "qgitdifflinealign.h"

#include <QChar>
#include <QString>
#include <QStringView>
#include <QVarLengthArray>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>

namespace {

constexpr int kMaxSimilarityChars = 160;
constexpr int kMaxInlineDpTokens = 300;
constexpr int kMaxBlockAlignSide = 300;
constexpr int kMaxBlockAlignCells = 40000;

QString trimHorizontalWhitespace(const QString &str)
{
    qsizetype start = 0;
    qsizetype end = str.size();
    while (start < end && (str.at(start) == u' ' || str.at(start) == u'\t'))
        ++start;
    while (end > start && (str.at(end - 1) == u' ' || str.at(end - 1) == u'\t'))
        --end;
    return str.mid(start, end - start);
}

bool isLeadingModifierOrTypeKeyword(QStringView ident)
{
    static const QStringView keywords[] = {
        u"const", u"static", u"inline", u"virtual", u"explicit",
        u"constexpr", u"consteval", u"mutable", u"volatile", u"extern",
        u"unsigned", u"signed", u"short", u"long", u"auto",
        u"void", u"bool", u"int", u"char", u"float", u"double",
        u"size_t", u"qsizetype", u"uint8_t", u"uint16_t", u"uint32_t", u"uint64_t",
        u"int32_t", u"int64_t", u"return", u"emit", u"typename",
        u"class", u"struct", u"enum"
    };
    for (const QStringView kw : keywords) {
        if (ident == kw)
            return true;
    }
    return false;
}

QString extractSubjectIdentifier(QStringView trimmed)
{
    const qsizetype len = trimmed.size();
    qsizetype i = 0;
    QString firstIdent;

    while (i < len) {
        const QChar ch = trimmed.at(i);
        if ((ch.isLetter() || ch == u'_') && !ch.isDigit()) {
            const qsizetype start = i;
            ++i;
            while (i < len && (trimmed.at(i).isLetterOrNumber() || trimmed.at(i) == u'_'))
                ++i;
            const QStringView ident = trimmed.mid(start, i - start);
            if (firstIdent.isEmpty()) {
                firstIdent = ident.toString();
                if (!isLeadingModifierOrTypeKeyword(ident))
                    return firstIdent;
            } else {
                return ident.toString();
            }
        } else {
            // Skip digits/non-identifier characters; if inside a numeric literal like 123abc, skip alnum run
            if (ch.isDigit()) {
                while (i < len && (trimmed.at(i).isLetterOrNumber() || trimmed.at(i) == u'_'))
                    ++i;
            } else {
                ++i;
            }
        }
    }

    return firstIdent;
}

uint64_t computeBigramMask(QStringView text)
{
    uint64_t mask = 0;
    for (qsizetype i = 0; i + 1 < text.size(); ++i) {
        const uint32_t c0 = text.at(i).unicode();
        const uint32_t c1 = text.at(i + 1).unicode();
        const uint32_t bit = (c0 * 131u + c1) & 63u;
        mask |= (uint64_t(1) << bit);
    }
    return mask;
}

struct PreparedLine
{
    QString trimmed;
    QStringView capped;
    QString subjectId;
    uint64_t bigramMask = 0;
};

PreparedLine prepareLine(const QByteArray &rawLine)
{
    PreparedLine pl;
    const QByteArray stripped = QGitDiffLineAlign::stripLineEnding(rawLine);
    pl.trimmed = trimHorizontalWhitespace(QString::fromUtf8(stripped));
    pl.capped = QStringView(pl.trimmed).left(kMaxSimilarityChars);
    pl.subjectId = extractSubjectIdentifier(pl.trimmed);
    pl.bigramMask = computeBigramMask(pl.capped);
    return pl;
}

int computeMidLcsLength(QStringView aMid, QStringView bMid)
{
    const int m = static_cast<int>(aMid.size());
    const int n = static_cast<int>(bMid.size());
    if (m == 0 || n == 0)
        return 0;

    QVarLengthArray<int, kMaxSimilarityChars + 2> dp(n + 1, 0);
    for (int i = 1; i <= m; ++i) {
        int prevDiag = 0;
        const QChar ca = aMid.at(i - 1);
        for (int j = 1; j <= n; ++j) {
            const int savedUp = dp[j];
            if (ca == bMid.at(j - 1)) {
                dp[j] = prevDiag + 1;
            } else if (dp[j - 1] > dp[j]) {
                dp[j] = dp[j - 1];
            }
            prevDiag = savedUp;
        }
    }
    return dp[n];
}

double preparedSimilarity(const PreparedLine &a, const PreparedLine &b, double minGate, bool useBigramGate)
{
    if (a.trimmed.isEmpty() && b.trimmed.isEmpty())
        return 0.50;
    if (a.trimmed.isEmpty() || b.trimmed.isEmpty())
        return 0.0;
    if (a.trimmed == b.trimmed)
        return 1.0;

    const int la = static_cast<int>(a.capped.size());
    const int lb = static_cast<int>(b.capped.size());
    const int denom = la + lb;
    if (denom == 0)
        return 0.0;

    const bool bothHaveSubject = !a.subjectId.isEmpty() && !b.subjectId.isEmpty();
    const bool sameSubject = bothHaveSubject && (a.subjectId == b.subjectId);

    const double maxPossibleCharSim = (2.0 * std::min(la, lb)) / denom;
    const double upperBound = bothHaveSubject
        ? (0.75 * maxPossibleCharSim + (sameSubject ? 0.25 : 0.0))
        : maxPossibleCharSim;

    if (upperBound < minGate)
        return 0.0;

    if (useBigramGate && la >= 4 && lb >= 4 && !sameSubject) {
        const int bitsA = std::popcount(a.bigramMask);
        const int bitsB = std::popcount(b.bigramMask);
        const int sharedBits = std::popcount(a.bigramMask & b.bigramMask);
        if ((bitsA + bitsB) > 0 && (2.0 * sharedBits) / (bitsA + bitsB) < 0.18)
            return 0.0;
    }

    int commonPrefixLen = 0;
    const int minLen = std::min(la, lb);
    while (commonPrefixLen < minLen && a.capped.at(commonPrefixLen) == b.capped.at(commonPrefixLen))
        ++commonPrefixLen;

    int commonSuffixLen = 0;
    while (commonSuffixLen < (minLen - commonPrefixLen)
           && a.capped.at(la - 1 - commonSuffixLen) == b.capped.at(lb - 1 - commonSuffixLen)) {
        ++commonSuffixLen;
    }

    const int midLcs = computeMidLcsLength(
        a.capped.mid(commonPrefixLen, la - commonPrefixLen - commonSuffixLen),
        b.capped.mid(commonPrefixLen, lb - commonPrefixLen - commonSuffixLen));

    const int lcsLen = commonPrefixLen + commonSuffixLen + midLcs;
    const double charSim = (2.0 * lcsLen) / denom;
    const double prefixRatio = (2.0 * commonPrefixLen) / denom;

    if (bothHaveSubject)
        return 0.65 * charSim + (sameSubject ? 0.25 : 0.0) + 0.10 * prefixRatio;

    return 0.90 * charSim + 0.10 * prefixRatio;
}

enum class TokenKind {
    Ident,
    Other
};

struct Utf8Codepoint {
    char32_t cp = 0;
    int byteLen = 1;
    bool valid = false;
};

Utf8Codepoint decodeUtf8At(const QByteArray &text, int pos)
{
    Utf8Codepoint res;
    const int n = static_cast<int>(text.size());
    if (pos >= n)
        return res;

    const unsigned char b0 = static_cast<unsigned char>(text[pos]);
    if (b0 < 0x80) {
        res.cp = b0;
        res.byteLen = 1;
        res.valid = true;
        return res;
    }

    auto isCont = [](unsigned char b) { return (b & 0xC0u) == 0x80u; };

    if ((b0 & 0xE0u) == 0xC0u && pos + 1 < n) {
        const unsigned char b1 = static_cast<unsigned char>(text[pos + 1]);
        if (isCont(b1) && b0 >= 0xC2u) {
            res.cp = (char32_t(b0 & 0x1Fu) << 6) | char32_t(b1 & 0x3Fu);
            res.byteLen = 2;
            res.valid = true;
            return res;
        }
    } else if ((b0 & 0xF0u) == 0xE0u && pos + 2 < n) {
        const unsigned char b1 = static_cast<unsigned char>(text[pos + 1]);
        const unsigned char b2 = static_cast<unsigned char>(text[pos + 2]);
        if (isCont(b1) && isCont(b2)) {
            const char32_t cp = (char32_t(b0 & 0x0Fu) << 12) | (char32_t(b1 & 0x3Fu) << 6) | char32_t(b2 & 0x3Fu);
            if (cp >= 0x800u && !(cp >= 0xD800u && cp <= 0xDFFFu)) {
                res.cp = cp;
                res.byteLen = 3;
                res.valid = true;
                return res;
            }
        }
    } else if ((b0 & 0xF8u) == 0xF0u && pos + 3 < n) {
        const unsigned char b1 = static_cast<unsigned char>(text[pos + 1]);
        const unsigned char b2 = static_cast<unsigned char>(text[pos + 2]);
        const unsigned char b3 = static_cast<unsigned char>(text[pos + 3]);
        if (isCont(b1) && isCont(b2) && isCont(b3)) {
            const char32_t cp = (char32_t(b0 & 0x07u) << 18) | (char32_t(b1 & 0x3Fu) << 12)
                              | (char32_t(b2 & 0x3Fu) << 6) | char32_t(b3 & 0x3Fu);
            if (cp >= 0x10000u && cp <= 0x10FFFFu) {
                res.cp = cp;
                res.byteLen = 4;
                res.valid = true;
                return res;
            }
        }
    }

    res.cp = 0xFFFDu;
    res.byteLen = 1;
    res.valid = false;
    return res;
}

bool isIdentCodepoint(char32_t cp)
{
    return cp == U'_' || QChar::isLetterOrNumber(cp);
}

QVector<QByteArray> tokenizeUtf8(const QByteArray &text, bool wordLevel)
{
    QVector<QByteArray> tokens;
    const int n = static_cast<int>(text.size());
    int pos = 0;

    if (!wordLevel) {
        while (pos < n) {
            const Utf8Codepoint dec = decodeUtf8At(text, pos);
            tokens.append(text.mid(pos, dec.byteLen));
            pos += dec.byteLen;
        }
        return tokens;
    }

    while (pos < n) {
        const Utf8Codepoint first = decodeUtf8At(text, pos);
        if (first.valid && isIdentCodepoint(first.cp)) {
            const int start = pos;
            pos += first.byteLen;
            while (pos < n) {
                const Utf8Codepoint next = decodeUtf8At(text, pos);
                if (!next.valid || !isIdentCodepoint(next.cp))
                    break;
                pos += next.byteLen;
            }
            tokens.append(text.mid(start, pos - start));
        } else {
            tokens.append(text.mid(pos, first.byteLen));
            pos += first.byteLen;
        }
    }

    return tokens;
}

} // namespace

namespace QGitDiffLineAlign {

QByteArray stripLineEnding(const QByteArray &line)
{
    qsizetype end = line.size();
    while (end > 0 && (line.at(end - 1) == '\n' || line.at(end - 1) == '\r'))
        --end;
    return line.left(end);
}

double lineSimilarity(const QByteArray &oldLine, const QByteArray &newLine)
{
    const PreparedLine a = prepareLine(oldLine);
    const PreparedLine b = prepareLine(newLine);
    return preparedSimilarity(a, b, 0.0, false);
}

QVector<std::pair<int, int>> alignChangeBlock(
    const QVector<QByteArray> &deletedLines,
    const QVector<QByteArray> &addedLines,
    double minSimilarity)
{
    const int M = static_cast<int>(deletedLines.size());
    const int N = static_cast<int>(addedLines.size());
    QVector<std::pair<int, int>> result;

    if (M == 0 || N == 0)
        return result;

    if (M > kMaxBlockAlignSide || N > kMaxBlockAlignSide || M * N > kMaxBlockAlignCells) {
        const int pairs = std::min(M, N);
        for (int p = 0; p < pairs; ++p) {
            if (lineSimilarity(deletedLines.at(p), addedLines.at(p)) >= minSimilarity)
                result.append({p, p});
        }
        return result;
    }

    QVector<PreparedLine> prepDel;
    prepDel.reserve(M);
    for (const QByteArray &dl : deletedLines)
        prepDel.append(prepareLine(dl));

    QVector<PreparedLine> prepAdd;
    prepAdd.reserve(N);
    for (const QByteArray &al : addedLines)
        prepAdd.append(prepareLine(al));

    const bool useBigramGate = (M * N > 2500);
    const int stride = N + 1;
    QVector<double> dp((M + 1) * stride, 0.0);
    // choice: 0 = skip deleted (i+1, j), 1 = skip added (i, j+1), 2 = pair (i, j)
    QVector<uint8_t> choice((M + 1) * stride, 0);

    for (int i = M - 1; i >= 0; --i) {
        for (int j = N - 1; j >= 0; --j) {
            const int idx = i * stride + j;
            const double skipDel = dp[(i + 1) * stride + j];
            const double skipAdd = dp[i * stride + (j + 1)];

            double best = skipDel;
            uint8_t bestChoice = 0;
            if (skipAdd > best) {
                best = skipAdd;
                bestChoice = 1;
            }

            const double sim = preparedSimilarity(prepDel.at(i), prepAdd.at(j), minSimilarity, useBigramGate);
            if (sim >= minSimilarity) {
                const double drift = std::abs(static_cast<double>(i) / M - static_cast<double>(j) / N);
                const double effectiveScore = sim - 0.001 * drift;
                const double pairVal = effectiveScore + dp[(i + 1) * stride + (j + 1)];
                if (pairVal >= best) {
                    best = pairVal;
                    bestChoice = 2;
                }
            }

            dp[idx] = best;
            choice[idx] = bestChoice;
        }
    }

    int i = 0;
    int j = 0;
    while (i < M && j < N) {
        const uint8_t c = choice[i * stride + j];
        if (c == 2) {
            result.append({i, j});
            ++i;
            ++j;
        } else if (c == 0) {
            ++i;
        } else {
            ++j;
        }
    }

    return result;
}

QVector<QGitDiffInlineRange> computeChangedRanges(
    const QByteArray &reference,
    const QByteArray &target,
    bool wordLevel)
{
    const QVector<QByteArray> ta = tokenizeUtf8(reference, wordLevel);
    const QVector<QByteArray> tb = tokenizeUtf8(target, wordLevel);

    const int m = static_cast<int>(ta.size());
    const int n = static_cast<int>(tb.size());
    if (n == 0)
        return {};

    QVector<bool> matched(n, false);

    int prefix = 0;
    const int minLen = std::min(m, n);
    while (prefix < minLen && ta.at(prefix) == tb.at(prefix)) {
        matched[prefix] = true;
        ++prefix;
    }

    int suffix = 0;
    while (suffix < (minLen - prefix) && ta.at(m - 1 - suffix) == tb.at(n - 1 - suffix)) {
        matched[n - 1 - suffix] = true;
        ++suffix;
    }

    const int midM = m - prefix - suffix;
    const int midN = n - prefix - suffix;

    if (midM > 0 && midN > 0 && midM <= kMaxInlineDpTokens && midN <= kMaxInlineDpTokens) {
        const int stride = midN + 1;
        QVector<int> dp((midM + 1) * stride, 0);
        for (int i = 1; i <= midM; ++i) {
            for (int j = 1; j <= midN; ++j) {
                if (ta.at(prefix + i - 1) == tb.at(prefix + j - 1)) {
                    dp[i * stride + j] = dp[(i - 1) * stride + (j - 1)] + 1;
                } else {
                    dp[i * stride + j] = std::max(dp[(i - 1) * stride + j], dp[i * stride + (j - 1)]);
                }
            }
        }

        int i = midM;
        int j = midN;
        while (i > 0 && j > 0) {
            if (ta.at(prefix + i - 1) == tb.at(prefix + j - 1)) {
                matched[prefix + j - 1] = true;
                --i;
                --j;
            } else if (dp[(i - 1) * stride + j] >= dp[i * stride + (j - 1)]) {
                --i;
            } else {
                --j;
            }
        }
    }

    QVector<QGitDiffInlineRange> ranges;
    int bytePos = 0;
    for (int k = 0; k < n; ++k) {
        const int tokenLen = static_cast<int>(tb.at(k).size());
        if (!matched.at(k)) {
            if (!ranges.isEmpty() && ranges.last().start + ranges.last().length == bytePos) {
                ranges.last().length += tokenLen;
            } else {
                QGitDiffInlineRange r;
                r.start = bytePos;
                r.length = tokenLen;
                ranges.append(r);
            }
        }
        bytePos += tokenLen;
    }

    return ranges;
}

} // namespace QGitDiffLineAlign
