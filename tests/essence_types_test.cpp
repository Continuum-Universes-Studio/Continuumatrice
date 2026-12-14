#include <gtest/gtest.h>
#include <libcockatrice/card/card_info.h>
#include <libcockatrice/card/essence_types.h>
#include <libcockatrice/utility/essence_counter.h>

#include <QHash>
#include <QString>
#include <limits>

TEST(EssenceTypesTest, HasExactlySixteenCanonicalSymbols)
{
    EXPECT_EQ(Essence::symbols(), QStringLiteral("MSOGEAQCJBRLVTDN"));
    EXPECT_EQ(Essence::symbols().size(), 16);
    EXPECT_TRUE(Essence::isSymbol(QChar('N'))); // N is colorless.
    EXPECT_TRUE(Essence::isSymbol(QChar('J'))); // J is Jasper, between C and B.
    EXPECT_TRUE(Essence::isSymbol(QChar('D')));
    EXPECT_FALSE(Essence::isSymbol(QChar('P'))); // P is a legacy alias, not a canonical symbol.
    EXPECT_FALSE(Essence::isSymbol(QChar('W'))); // MTG white is not Essence.
    EXPECT_FALSE(Essence::isSymbol(QChar('U'))); // MTG blue is not Essence.
}

TEST(EssenceTypesTest, NetworkCounterNamesHaveStableRoundTrip)
{
    EXPECT_EQ(Essence::symbols(), EssenceCounter::symbols());
    int position = 1; // Counter id 0 is the existing life counter.
    for (const QChar code : EssenceCounter::symbols()) {
        const QString networkName = EssenceCounter::name(code);
        EXPECT_TRUE(networkName.startsWith(QStringLiteral("essence:")));
        EXPECT_EQ(EssenceCounter::codeFromName(networkName), code);
        EXPECT_TRUE(EssenceCounter::isEssenceCounter(networkName));
        ++position;
    }
    EXPECT_EQ(position, 17);
    EXPECT_TRUE(EssenceCounter::name(QChar('W')).isEmpty());
    EXPECT_EQ(EssenceCounter::name(QChar('P')), QStringLiteral("essence:D"));
    EXPECT_EQ(EssenceCounter::codeFromName(QStringLiteral("essence:P")), QChar('D'));
    EXPECT_FALSE(EssenceCounter::isEssenceCounter(QStringLiteral("essence:W")));
    EXPECT_FALSE(EssenceCounter::isEssenceCounter(QStringLiteral("essence:MM")));
    EXPECT_FALSE(EssenceCounter::isEssenceCounter(QStringLiteral("life")));
    EXPECT_EQ(EssenceCounter::clampBalance(-1), 0);
    EXPECT_EQ(EssenceCounter::clampBalance(-900), 0);
    EXPECT_EQ(EssenceCounter::clampBalance(0), 0);
    EXPECT_EQ(EssenceCounter::clampBalance(19), 19);
}

TEST(EssenceTypesTest, PersistentAndTemporaryBalancesHaveDistinctNetworkNames)
{
    for (QChar code : EssenceCounter::symbols()) {
        EXPECT_EQ(EssenceCounter::poolCode(EssenceCounter::name(code)), code);
        EXPECT_EQ(EssenceCounter::poolCode(EssenceCounter::wellName(code)), code);
        EXPECT_EQ(EssenceCounter::poolCode(EssenceCounter::temporaryName(code)), code);
        EXPECT_EQ(EssenceCounter::poolKind(EssenceCounter::wellName(code)), EssenceCounter::PoolKind::Well);
        EXPECT_EQ(EssenceCounter::poolKind(EssenceCounter::temporaryName(code)), EssenceCounter::PoolKind::Temporary);
        EXPECT_TRUE(EssenceCounter::isEssenceCounter(EssenceCounter::wellName(code)));
        EXPECT_TRUE(EssenceCounter::isEssenceCounter(EssenceCounter::temporaryName(code)));
    }
    EXPECT_EQ(EssenceCounter::poolKind(QStringLiteral("essence-well:GG")), EssenceCounter::PoolKind::None);
    EXPECT_EQ(EssenceCounter::poolKind(QStringLiteral("life")), EssenceCounter::PoolKind::None);
}

TEST(EssenceTypesTest, WellCountersAreReadyImmediatelyAndRefreshAtPass)
{
    EssenceCounter::Pool bloodstone;
    bloodstone.grantPermanent(2);
    EXPECT_EQ(bloodstone.well, 2);
    EXPECT_EQ(bloodstone.available, 2);
    bloodstone.spend(1);
    EXPECT_EQ(bloodstone.available, 1);
    bloodstone.grantPermanent(1);
    EXPECT_EQ(bloodstone.available, 2);
    EXPECT_EQ(bloodstone.well, 3);
    bloodstone.refresh();
    EXPECT_EQ(bloodstone.available, 3);
    EXPECT_EQ(bloodstone.well, 3);
}

TEST(EssenceTypesTest, TemporaryEssenceIsSpentFirstAndExpiresAtPass)
{
    EssenceCounter::Pool sunstone;
    sunstone.grantPermanent(2);
    sunstone.grantTemporary(3);
    EXPECT_EQ(sunstone.available, 5);
    sunstone.spend(4);
    EXPECT_EQ(sunstone.temporary, 0);
    EXPECT_EQ(sunstone.available, 1);
    sunstone.grantTemporary(2);
    sunstone.refresh();
    EXPECT_EQ(sunstone.temporary, 0);
    EXPECT_EQ(sunstone.available, 2);
}

TEST(EssenceTypesTest, SettingWellAndTemporaryCannotMakeNegativeBalances)
{
    EssenceCounter::Pool pool;
    pool.grantPermanent(3);
    pool.spend(2);
    pool.setWell(1);
    EXPECT_EQ(pool.well, 1);
    EXPECT_EQ(pool.available, 0);
    pool.setTemporary(4);
    pool.setAvailable(2);
    EXPECT_EQ(pool.temporary, 2);
    EXPECT_EQ(pool.available, 2);
    pool.setTemporary(-10);
    pool.setWell(-10);
    EXPECT_EQ(pool.well, 0);
    EXPECT_EQ(pool.available, 0);
}

TEST(EssenceTypesTest, ResourceAmountsSaturateWithoutOverflow)
{
    EssenceCounter::Pool pool;
    pool.grantPermanent(std::numeric_limits<int>::max());
    pool.grantPermanent(1);
    pool.grantTemporary(1);
    EXPECT_EQ(pool.well, std::numeric_limits<int>::max());
    EXPECT_EQ(pool.available, std::numeric_limits<int>::max());
    EXPECT_EQ(pool.temporary, 0);
    pool.spend(std::numeric_limits<int>::max());
    EXPECT_EQ(pool.available, 0);
    pool.refresh();
    EXPECT_EQ(pool.available, std::numeric_limits<int>::max());
}

TEST(EssenceTypesTest, ParsesAllBracedAndUnbracedTypes)
{
    const QString raw = QStringLiteral("{M}{S}{O}{G}{E}{A}{Q}{C}{J}{B}{R}{L}{V}{T}{D}{N}");
    EXPECT_EQ(Essence::parseCost(raw).join(QString()), Essence::symbols());
    EXPECT_EQ(Essence::parseCost(QStringLiteral("MSN")).join(QString()), QStringLiteral("MSN"));
    EXPECT_EQ(Essence::parseCost(QStringLiteral("{C}{J}{B}{N}")).join(QString()), QStringLiteral("CJBN"));
    EXPECT_EQ(Essence::parseCost(QStringLiteral("{P}P")).join(QString()), QStringLiteral("DD"));
    EXPECT_EQ(Essence::parseCost(QStringLiteral("{2}{N}{M}")).join(QStringLiteral("|")),
              QStringLiteral("2|N|M"));
}

TEST(EssenceTypesTest, RejectsUnknownLegacyAndHybridCodes)
{
    EXPECT_TRUE(Essence::parseCost(QStringLiteral("{W}{U}{Z}{M/N}")).isEmpty());
    EXPECT_EQ(Essence::parseCost(QStringLiteral("{N}")), QStringList{QStringLiteral("N")});
}

TEST(EssenceTypesTest, NormalizesUniqueIdentityInCanonicalOrder)
{
    EXPECT_EQ(Essence::normalizeIdentity(QStringLiteral("NSSMMO")), QStringLiteral("MSON"));
    EXPECT_EQ(Essence::normalizeIdentity(QStringLiteral("NP")), QStringLiteral("DN"));
    EXPECT_EQ(Essence::normalizeIdentity(QStringLiteral("N")), QStringLiteral("N"));
    EXPECT_EQ(Essence::normalizeIdentity(QStringLiteral("BJNJC")), QStringLiteral("CJBN"));
    EXPECT_EQ(Essence::normalizeIdentity(QStringLiteral("WU")), QString());
}

TEST(EssenceTypesTest, NormalizesLegacyCostCodeAndPreservesUnsupportedText)
{
    EXPECT_EQ(Essence::normalizeCostSymbols(QStringLiteral("{2}{p}m")), QStringLiteral("{2}{D}M"));
    EXPECT_EQ(Essence::normalizeCostSymbols(QStringLiteral("Power")), QStringLiteral("Power"));
}

TEST(EssenceTypesTest, NativePropertiesTakePrecedenceOverLegacyFallbacks)
{
    const QHash<QString, QString> props = {
        {QStringLiteral("essencecost"), QStringLiteral("{M}{N}")},
        {QStringLiteral("essence"), QStringLiteral("NM")},
        {QStringLiteral("essencevalue"), QStringLiteral("2")},
        {QStringLiteral("manacost"), QStringLiteral("{W}{U}")},
        {QStringLiteral("colors"), QStringLiteral("WU")},
        {QStringLiteral("cmc"), QStringLiteral("9")}
    };

    const CardInfoPtr card = CardInfo::newInstance(QStringLiteral("Essence Test"),
                                                   QString(), false, props, {}, {}, {}, {});
    ASSERT_TRUE(card);
    EXPECT_EQ(card->getManaCost(), QStringLiteral("{M}{N}"));
    EXPECT_EQ(card->getEssenceTypes(), QStringLiteral("MN"));
    EXPECT_EQ(card->getColors(), QStringLiteral("MN"));
    EXPECT_EQ(card->getCmc(), QStringLiteral("2"));
}
