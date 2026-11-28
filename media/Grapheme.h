#pragma once
#include <QString>
#include <QTextBoundaryFinder>
namespace MediaText {
// Wire limits count UTF-16 units; never cut a surrogate, combining sequence or ZWJ cluster.
inline QString bounded(const QString &text, int limit = 1024) {
    if (limit <= 0)
        return {};
    if (text.size() <= limit)
        return text;
    // Include the next full code point so the artificial end cannot be mistaken
    // for an allowed boundary; do not scan an unbounded source string.
    const auto prefix = text.left(limit + 2);
    QTextBoundaryFinder boundaries(QTextBoundaryFinder::Grapheme, prefix);
    int last = 0;
    for (int next = boundaries.toNextBoundary(); next >= 0 && next <= limit;
         next = boundaries.toNextBoundary())
        last = next;
    return text.left(last);
}
} // namespace MediaText
