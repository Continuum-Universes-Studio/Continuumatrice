#ifndef CONTINUUM_ELEMENT_SYMBOLS_H
#define CONTINUUM_ELEMENT_SYMBOLS_H

#include <QDir>
#include <QFileInfo>
#include <QList>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

namespace ContinuumElementSymbols
{
struct Symbol
{
    QString token;
    QChar code;
    QString imageName;
};

// These token-to-glyph mappings mirror continuum-elements.mse-symbol-font.
inline const QList<Symbol> &all()
{
    static const QList<Symbol> symbols{
        {QStringLiteral("#BIO"), QLatin1Char('B'), QStringLiteral("bio.png")},
        {QStringLiteral("#CRYO"), QLatin1Char('C'), QStringLiteral("cryo.png")},
        {QStringLiteral("#LIGHT"), QLatin1Char('L'), QStringLiteral("light.png")},
        {QStringLiteral("#ELECTRIC"), QLatin1Char('Z'), QStringLiteral("electric.png")},
        {QStringLiteral("#ENERGY"), QLatin1Char('E'), QStringLiteral("energy.png")},
        {QStringLiteral("#ION"), QLatin1Char('I'), QStringLiteral("ion.png")},
        {QStringLiteral("#MAGNETIC"), QLatin1Char('M'), QStringLiteral("magnetic.png")},
        {QStringLiteral("#OMEGA"), QChar(0x03A9), QStringLiteral("omega.png")},
        {QStringLiteral("#OMNI"), QLatin1Char('O'), QStringLiteral("omni.png")},
        {QStringLiteral("#PHYSICAL"), QLatin1Char('P'), QStringLiteral("physical.png")},
        {QStringLiteral("#PSIONIC"), QLatin1Char('S'), QStringLiteral("psionic.png")},
        {QStringLiteral("#THERMAL"), QLatin1Char('T'), QStringLiteral("thermal.png")},
        {QStringLiteral("#ELDRITCH"), QLatin1Char('Q'), QStringLiteral("eldritch.png")},
        {QStringLiteral("#VOID"), QLatin1Char('V'), QStringLiteral("void.png")},
        {QStringLiteral("#DARKNESS"), QLatin1Char('D'), QStringLiteral("darkness.png")},
    };
    return symbols;
}

inline const QRegularExpression &inlineTokenPattern()
{
    static const QRegularExpression pattern(
        QStringLiteral(R"(#(?:DARKNESS|MAGNETIC|PHYSICAL|ELECTRIC|ELDRITCH|THERMAL|PSIONIC|ENERGY|OMEGA|CRYO|LIGHT|OMNI|BIO|ION|VOID|DARK)(?![A-Za-z0-9_]))"),
        QRegularExpression::CaseInsensitiveOption);
    return pattern;
}

inline QStringList extractInlineTokens(const QString &text)
{
    QStringList result;
    auto matches = inlineTokenPattern().globalMatch(text);
    while (matches.hasNext()) {
        result.append(matches.next().captured());
    }
    return result;
}

inline void stripAutoMarkup(QString &text)
{
    text.replace(QRegularExpression(QStringLiteral(R"(</?sym-auto>)"), QRegularExpression::CaseInsensitiveOption),
                 QString());
}

inline QString removeInlineTokens(QString text)
{
    text.remove(inlineTokenPattern());
    stripAutoMarkup(text);
    return text;
}

inline const Symbol *find(const QString &token)
{
    for (const Symbol &symbol : all()) {
        if (symbol.token.compare(token, Qt::CaseInsensitive) == 0 ||
            (symbol.token == QLatin1String("#DARKNESS") && token.compare(QStringLiteral("#DARK"), Qt::CaseInsensitive) == 0)) {
            return &symbol;
        }
    }
    return nullptr;
}

inline QString imageResource(const Symbol &symbol)
{
    const QString stem = symbol.imageName.left(symbol.imageName.lastIndexOf(QLatin1Char('.')));
    // Search each theme root in priority order, before falling back to the
    // bundled resources. A user theme's PNG must beat a bundled SVG.
    for (const QString &root : QDir::searchPaths(QStringLiteral("theme"))) {
        const QString base = QDir(root).filePath(QStringLiteral("icons/elements/") + stem);
        for (const QString &extension : {QStringLiteral(".svg"), QStringLiteral(".png")}) {
            if (QFileInfo::exists(base + extension)) {
                return base + extension;
            }
        }
    }
    const QString bundledSvg = QStringLiteral(":/resources/icons/elements/") + stem + QStringLiteral(".svg");
    if (QFileInfo::exists(bundledSvg)) {
        return bundledSvg;
    }
    return QStringLiteral(":/resources/icons/elements/") + symbol.imageName;
}

inline QString renderInlineTokens(QString text)
{
    stripAutoMarkup(text);
    auto matches = inlineTokenPattern().globalMatch(text);
    QString output;
    qsizetype cursor = 0;
    while (matches.hasNext()) {
        const auto match = matches.next();
        const Symbol *symbol = find(match.captured());
        if (!symbol) {
            continue;
        }
        output += text.mid(cursor, match.capturedStart() - cursor);
        output += QStringLiteral("<img src=\"%1\" width=\"14\" height=\"14\"/>").arg(imageResource(*symbol));
        cursor = match.capturedEnd();
    }
    output += text.mid(cursor);
    return output;
}
} // namespace ContinuumElementSymbols

#endif // CONTINUUM_ELEMENT_SYMBOLS_H
