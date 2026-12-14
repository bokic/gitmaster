// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QVector>
#include <utility>

// A single highlighted segment within a diff line (character or word range)
struct QGitDiffInlineRange
{
    int start = 0; // byte offset in the UTF-8 content
    int length = 0;
    int charStart = 0;
    int charLength = 0;
};

namespace QGitDiffLineAlign {

QByteArray stripLineEnding(const QByteArray &line);

double lineSimilarity(const QByteArray &oldLine, const QByteArray &newLine);

QVector<std::pair<int, int>> alignChangeBlock(
    const QVector<QByteArray> &deletedLines,
    const QVector<QByteArray> &addedLines,
    double minSimilarity = 0.35);

QVector<QGitDiffInlineRange> computeChangedRanges(
    const QByteArray &reference,
    const QByteArray &target,
    bool wordLevel);

} // namespace QGitDiffLineAlign
