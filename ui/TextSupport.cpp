#include "TextSupport.h"
#include <QFontDatabase>
#include <QGuiApplication>
namespace TextSupport {
QFont configure() {
    const auto available = QFontDatabase::families();
    const QList<QPair<QChar::Script, QStringList>> fallbacks = {
        {QChar::Script_Han, {"Noto Sans CJK JP", "Noto Sans CJK SC", "Noto Sans CJK TC"}},
        {QChar::Script_Hiragana, {"Noto Sans CJK JP"}},
        {QChar::Script_Katakana, {"Noto Sans CJK JP"}},
        {QChar::Script_Hangul, {"Noto Sans CJK KR"}},
        {QChar::Script_Arabic, {"Noto Sans Arabic"}},
        {QChar::Script_Devanagari, {"Noto Sans Devanagari"}}};
    for (const auto &entry : fallbacks)
        for (const auto &family : entry.second)
            if (available.contains(family))
                QFontDatabase::addApplicationFallbackFontFamily(entry.first, family);
    QFont font(available.contains("Noto Sans") ? "Noto Sans" : "DejaVu Sans");
    font.setStyleStrategy(QFont::StyleStrategy(QFont::PreferAntialias | QFont::ContextFontMerging));
    QGuiApplication::setFont(font);
    return font;
}
QStringList missingFontFamilies() {
    QStringList missing;
    const auto available = QFontDatabase::families();
    for (const auto &f : QStringList{"Noto Sans", "Noto Sans CJK JP", "Noto Sans CJK KR",
                                     "Noto Sans Arabic", "Noto Sans Devanagari"})
        if (!available.contains(f))
            missing << f;
    return missing;
}
} // namespace TextSupport
