#ifndef CONTINUUMATRICE_ESSENCE_COUNTER_H
#define CONTINUUMATRICE_ESSENCE_COUNTER_H

#include <QChar>
#include <QString>
#include <algorithm>
#include <limits>
#include <libcockatrice/utility/clamped_arithmetic.h>


namespace EssenceCounter
{
enum class PoolKind { None, Available, Well, Temporary };
// A single authoritative resource-code order shared by card metadata, the
// client match display, and the dedicated/local multiplayer servers.
// This is a protocol identity list, not a definition of gameplay generation.
inline const QString &symbols()
{
    static const QString value = QStringLiteral("MSOGEAQCJBRLVTDN");
    return value;
}

// P was the previous code for this Essence. Normalize it at the boundary so
// old snapshots/replays remain readable while all new state uses D.
inline QChar canonicalSymbol(QChar code)
{
    const QChar uppercase = code.toUpper();
    return uppercase == QChar('P') ? QChar('D') : uppercase;
}

inline bool isSymbol(QChar code)
{
    return symbols().contains(canonicalSymbol(code));
}

// Names are serialized by Cockatrice's existing ServerInfo_Counter protocol.
// Keep these stable for replays, game snapshots, and reconnects.
inline QString name(QChar code)
{
    return isSymbol(code) ? QStringLiteral("essence:") + canonicalSymbol(code) : QString();
}

inline QString wellName(QChar code)
{
    return isSymbol(code) ? QStringLiteral("essence-well:") + canonicalSymbol(code) : QString();
}

inline QString temporaryName(QChar code)
{
    return isSymbol(code) ? QStringLiteral("essence-temp:") + canonicalSymbol(code) : QString();
}

inline PoolKind poolKind(const QString &counterName)
{
    if (counterName.size() == 9 && counterName.startsWith(QStringLiteral("essence:")) &&
        isSymbol(counterName.at(8))) {
        return PoolKind::Available;
    }
    if (counterName.size() == 14 && counterName.startsWith(QStringLiteral("essence-well:")) &&
        isSymbol(counterName.at(13))) {
        return PoolKind::Well;
    }
    if (counterName.size() == 14 && counterName.startsWith(QStringLiteral("essence-temp:")) &&
        isSymbol(counterName.at(13))) {
        return PoolKind::Temporary;
    }
    return PoolKind::None;
}

inline QChar poolCode(const QString &counterName)
{
    return poolKind(counterName) == PoolKind::None ? QChar() : canonicalSymbol(counterName.back());
}

// The three balances are server-owned. Available includes ready Well counters
// and unspent temporary counters. Temporary Essence is spent first.
struct Pool
{
    int well = 0;
    int available = 0;
    int temporary = 0;

    void grantPermanent(int amount)
    {
        const int next = addClamped(well, amount, 0, std::numeric_limits<int>::max());
        available = addClamped(available, next - well, 0, std::numeric_limits<int>::max());
        well = next;
    }

    void grantTemporary(int amount)
    {
        const int next = addClamped(available, amount, 0, std::numeric_limits<int>::max());
        temporary += next - available;
        available = next;
    }

    void spend(int amount)
    {
        const int paid = std::min(std::max(amount, 0), available);
        temporary -= std::min(temporary, paid);
        available -= paid;
    }

    void setWell(int amount)
    {
        const int next = std::max(amount, 0);
        if (next >= well) {
            grantPermanent(next - well);
        } else {
            const int ready = available - temporary;
            available -= std::min(ready, well - next);
            well = next;
        }
    }

    void setTemporary(int amount)
    {
        const int next = std::max(amount, 0);
        if (next >= temporary) {
            grantTemporary(next - temporary);
        } else {
            available -= temporary - next;
            temporary = next;
        }
    }

    void setAvailable(int amount)
    {
        const int next = std::max(amount, 0);
        if (next >= available) {
            grantPermanent(next - available);
        } else {
            spend(available - next);
        }
    }

    void refresh()
    {
        available = well;
        temporary = 0;
    }
};

inline QChar codeFromName(const QString &counterName)
{
    constexpr qsizetype prefixSize = 8; // "essence:"
    if (counterName.size() != prefixSize + 1 ||
        !counterName.startsWith(QStringLiteral("essence:"))) {
        return QChar();
    }
    const QChar code = canonicalSymbol(counterName.at(prefixSize));
    return isSymbol(code) ? code : QChar();
}

// Resource balances cannot be negative. The caller handles overflow-safe
// addition separately; this function only clamps the final amount.
inline int clampBalance(int amount)
{
    return amount < 0 ? 0 : amount;
}

inline bool isEssenceCounter(const QString &counterName)
{
    return poolKind(counterName) != PoolKind::None;
}
} // namespace EssenceCounter

#endif // CONTINUUMATRICE_ESSENCE_COUNTER_H
