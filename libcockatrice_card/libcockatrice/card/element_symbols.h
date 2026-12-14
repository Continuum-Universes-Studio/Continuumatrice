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
        {QStringLiteral("#BIO"), QLatin1Char('B'), QStringLiteral("bio.svg")},
        {QStringLiteral("#CRYO"), QLatin1Char('C'), QStringLiteral("cryo.svg")},
        {QStringLiteral("#LIGHT"), QLatin1Char('L'), QStringLiteral("light.svg")},
        {QStringLiteral("#ELECTRIC"), QLatin1Char('Z'), QStringLiteral("electric.svg")},
        {QStringLiteral("#ENERGY"), QLatin1Char('E'), QStringLiteral("energy.svg")},
        {QStringLiteral("#ION"), QLatin1Char('I'), QStringLiteral("ion.svg")},
        {QStringLiteral("#MAGNETIC"), QLatin1Char('M'), QStringLiteral("magnetic.svg")},
        {QStringLiteral("#OMEGA"), QChar(0x03A9), QStringLiteral("omega.svg")},
        {QStringLiteral("#OMNI"), QLatin1Char('O'), QStringLiteral("omni.svg")},
        {QStringLiteral("#PHYSICAL"), QLatin1Char('P'), QStringLiteral("physical.svg")},
        {QStringLiteral("#PSIONIC"), QLatin1Char('S'), QStringLiteral("psionic.svg")},
        {QStringLiteral("#THERMAL"), QLatin1Char('T'), QStringLiteral("thermal.svg")},
        {QStringLiteral("#ELDRITCH"), QLatin1Char('Q'), QStringLiteral("eldritch.svg")},
        {QStringLiteral("#VOID"), QLatin1Char('V'), QStringLiteral("void.svg")},
        {QStringLiteral("#DARKNESS"), QLatin1Char('D'), QStringLiteral("darkness.svg")},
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
    // Theme-specific vectors take priority over the bundled vectors.
    for (const QString &root : QDir::searchPaths(QStringLiteral("theme"))) {
        const QString path = QDir(root).filePath(QStringLiteral("icons/elements/") + symbol.imageName);
        if (QFileInfo::exists(path)) {
            return path;
        }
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
