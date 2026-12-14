#include "card_info_text_widget.h"

#include "../../../client/settings/cache_settings.h"
#include "../../card_localization.h"
#include "../../element_symbol_image.h"
#include "libcockatrice/card/card_info.h"
#include "libcockatrice/card/element_symbols.h"
#include "libcockatrice/card/printing/printing_info.h"
#include "libcockatrice/card/set/card_set.h"
#include "libcockatrice/settings/cards_display_settings.h"

#include <QGridLayout>
#include <QImage>
#include <QLabel>
#include <QList>
#include <QScrollArea>
#include <QScrollBar>
#include <QSharedPointer>
#include <QSize>
#include <QStringList>
#include <QTextEdit>
#include <QTextDocument>
#include <QUrl>
#include <QVariant>
#include <QWidget>
#include <libcockatrice/card/game_specific_terms.h>
#include <libcockatrice/card/relation/card_relation.h>
#include <libcockatrice/utility/qt_utils.h>
#include <qnamespace.h>
#include <qobjectdefs.h>

CardInfoTextWidget::CardInfoTextWidget(QWidget *parent) : QFrame(parent)
{
    // Both QLabel and QTextEdit use QTextDocument for inline images. Supply
    // decoded images directly so SVGs work without an image-format plugin.
    const QTextDocument::ResourceProvider elementImage = [](const QUrl &url) -> QVariant {
        const QString path = url.toString(QUrl::FullyDecoded);
        for (const auto &symbol : ContinuumElementSymbols::all()) {
            if (path == ContinuumElementSymbols::imageResource(symbol)) {
                return ContinuumElementSymbolImage::load(path);
            }
        }
        return {};
    };
    propsLabel = new QLabel;
    propsLabel->setResourceProvider(elementImage);
    propsLabel->setOpenExternalLinks(false);
    propsLabel->setWordWrap(true);
    connect(propsLabel, SIGNAL(linkActivated(const QString &)), this, SIGNAL(linkActivated(const QString &)));

    textLabel = new QTextEdit();
    textLabel->document()->setResourceProvider(elementImage);
    textLabel->setReadOnly(true);
    textLabel->setMinimumSize(35, 35);

    propsScroll = QtUtils::makeScrollArea(this);
    propsScroll->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    propsScroll->setContentsMargins(0, 0, 0, 0);
    propsScroll->setFrameStyle(QFrame::NoFrame);
    propsScroll->setWidget(propsLabel);

    // blend into normal background color, note that themes may override this!
    propsScroll->viewport()->setStyleSheet("QWidget{background: transparent}");

    auto *grid = new QGridLayout(this);
    grid->addWidget(propsScroll, 0, 0);
    grid->addWidget(textLabel, 1, 0);
    grid->setRowStretch(0, 2);
    grid->setRowStretch(1, 1);

    retranslateUi();

    connect(&SettingsCache::instance().cardsDisplay(), &CardsDisplaySettings::cardLangChanged, this, [this] {
        if (currentCard) {
            setCard(currentCard);
        }
    });
}

void CardInfoTextWidget::setTexts(const QString &propsText, const QString &textText)
{
    propsScroll->setMaximumHeight(0); // reset the max height, otherwise the scrollbar will blink in and out sometimes
    propsLabel->setText(propsText);
    propsScroll->setMinimumWidth(propsLabel->minimumWidth() + propsScroll->verticalScrollBar()->width());
    propsScroll->setMaximumHeight(propsLabel->sizeHint().height());
    textLabel->setText(textText);
}

void CardInfoTextWidget::setCard(const ExactCard &exactCard)
{
    auto card = exactCard.getCardPtr();
    if (card == nullptr) {
        setTexts("", "");
        return;
    }

    QString text = "<table width=\"100%\" border=0 cellspacing=0 cellpadding=0>";
    text += QString("<tr><td>%1</td><td width=\"5\"></td><td>%2</td></tr>")
                .arg(tr("Name:"), CardLocalization::displayName(card).toHtmlEscaped());

    if (!exactCard.getPrinting().isEmpty()) {
        QString setShort = exactCard.getPrinting().getSet()->getShortName().toHtmlEscaped();
        QString cardNum = exactCard.getPrinting().getProperty("num").toHtmlEscaped();

        text += QString("<tr><td>%1</td><td></td><td>%2</td></tr>").arg(tr("Set:"), setShort);

        text += QString("<tr><td>%1</td><td></td><td>%2</td></tr>").arg(tr("Collector Number:"), cardNum);
    }

    QStringList cardProps = card->getProperties();
    for (const QString &key : cardProps) {
        if (key.contains("-")) {
            continue;
        }
        QString keyText = Mtg::getNicePropertyName(key).toHtmlEscaped() + ":";
        QString rawPropertyValue = card->getProperty(key);
        ContinuumElementSymbols::stripAutoMarkup(rawPropertyValue);
        QString propertyValue = rawPropertyValue.toHtmlEscaped();
        propertyValue = ContinuumElementSymbols::renderInlineTokens(propertyValue);
        text += QString("<tr><td>%1</td><td></td><td>%2</td></tr>").arg(keyText, propertyValue);
    }

    auto relatedCards = card->getAllRelatedCards();
    if (!relatedCards.empty()) {
        text += QString("<tr><td>%1</td><td width=\"5\"></td><td>").arg(tr("Related cards:"));

        for (auto *relatedCard : relatedCards) {
            QString tmp = relatedCard->getName().toHtmlEscaped();
            text += "<a href=\"" + tmp + "\">" + tmp + "</a><br>";
        }

        text += "</td></tr>";
    }

    text += "</table>";
    setTexts(text, ContinuumElementSymbols::renderInlineTokens(CardLocalization::displayText(card)));
    currentCard = exactCard;
}

void CardInfoTextWidget::setInvalidCardName(const QString &cardName)
{
    setTexts(tr("Unknown card:") + " " + cardName, "");
}

void CardInfoTextWidget::retranslateUi()
{
    /*
     * There's no way we can really translate the text currently being rendered.
     * The best we can do is invalidate the current text.
     */
    setTexts("", "");
}
