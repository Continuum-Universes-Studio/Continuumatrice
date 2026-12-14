#include "essence_pool_item.h"

#include "../../interface/pixel_map_generator.h"

#include <QFont>
#include <QGraphicsSceneHoverEvent>
#include <QGraphicsSceneMouseEvent>
#include <QInputDialog>
#include <QPainter>
#include <QPen>
#include <QRectF>
#include <QSize>
#include <QWidget>
#include <libcockatrice/game/board/counter_state.h>
#include <libcockatrice/game/player/player_actions.h>
#include <libcockatrice/game/player/player_info.h>
#include <libcockatrice/game/player/player_logic.h>
#include <libcockatrice/utility/essence_counter.h>

#include <limits>

EssencePoolItem::EssencePoolItem(PlayerLogic *_player, QGraphicsItem *parent)
    : QGraphicsObject(parent), player(_player)
{
    setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton);
    setAcceptHoverEvents(true);
    setZValue(5);

    connect(player, &PlayerLogic::counterAdded, this, &EssencePoolItem::attachCounter);
    connect(player, &PlayerLogic::counterRemoved, this, &EssencePoolItem::detachCounter);

    // Reconnect and late view construction must paint the full snapshot,
    // even when the counterAdded events happened before this item existed.
    for (CounterState *state : player->getCounters()) {
        attachCounter(state);
    }
    setToolTip(tr("Left: add Well | Ctrl+Left: temporary | Right: spend | Shift+Left: set Well"));
}

QRectF EssencePoolItem::boundingRect() const
{
    return QRectF(0, 0, Width, Height);
}

void EssencePoolItem::attachCounter(CounterState *state)
{
    if (!state) {
        return;
    }
    const QChar code = EssenceCounter::poolCode(state->getName());
    if (code.isNull()) {
        return;
    }
    switch (EssenceCounter::poolKind(state->getName())) {
    case EssenceCounter::PoolKind::Available: counters.insert(code, state); break;
    case EssenceCounter::PoolKind::Well: wellCounters.insert(code, state); break;
    case EssenceCounter::PoolKind::Temporary: temporaryCounters.insert(code, state); break;
    case EssenceCounter::PoolKind::None: return;
    }
    connect(state, &CounterState::valueChanged, this, [this](int, int, bool) { update(); });
    update();
}

void EssencePoolItem::detachCounter(int id)
{
    for (auto it = counters.begin(); it != counters.end();) {
        if (it.value() && it.value()->getId() == id) {
            it = counters.erase(it);
        } else {
            ++it;
        }
    }
    for (auto *pool : {&wellCounters, &temporaryCounters}) {
        for (auto it = pool->begin(); it != pool->end();) {
            if (it.value() && it.value()->getId() == id) {
                it = pool->erase(it);
            } else {
                ++it;
            }
        }
    }
    update();
}

CounterState *EssencePoolItem::stateFor(QChar code, EssenceCounter::PoolKind kind) const
{
    if (kind == EssenceCounter::PoolKind::Well) return wellCounters.value(code).data();
    if (kind == EssenceCounter::PoolKind::Temporary) return temporaryCounters.value(code).data();
    return counters.value(code).data();
}

QChar EssencePoolItem::codeAt(const QPointF &position) const
{
    const qreal x = position.x() * 2 - Padding;
    const qreal y = position.y() * 2 - HeaderHeight;
    if (x < 0 || y < 0 || x >= Columns * CellWidth || y >= 4 * CellHeight) {
        return QChar();
    }
    const int col = static_cast<int>(x) / CellWidth;
    const int row = static_cast<int>(y) / CellHeight;
    const int index = row * Columns + col;
    const QString &codes = EssenceCounter::symbols();
    return index >= 0 && index < codes.size() ? codes.at(index) : QChar();
}

void EssencePoolItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *)
{
    painter->save();
    // Keep drawing and hit testing in the original design coordinates.
    painter->scale(0.5, 0.5);
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(QPen(QColor(118, 125, 158), 1));
    painter->setBrush(QColor(16, 19, 31, 232));
    painter->drawRoundedRect(QRectF(0, 0, Width * 2, Height * 2).adjusted(0.5, 0.5, -0.5, -0.5), 7, 7);

    QFont titleFont = painter->font();
    titleFont.setBold(true);
    titleFont.setPixelSize(15);
    painter->setFont(titleFont);
    painter->setPen(QColor(236, 238, 248));
    painter->drawText(QRectF(8, 3, Width * 2 - 16, 24), Qt::AlignCenter, tr("ESSENCE POOL"));

    QFont countFont = painter->font();
    countFont.setBold(true);
    countFont.setPixelSize(12);
    painter->setFont(countFont);

    const QString &codes = EssenceCounter::symbols();
    for (int i = 0; i < codes.size(); ++i) {
        const QChar code = codes.at(i);
        const int col = i % Columns;
        const int row = i / Columns;
        const qreal x = Padding + col * CellWidth;
        const qreal y = HeaderHeight + row * CellHeight;
        const QRectF tile(x, y, CellWidth - 3, CellHeight - 3);

        painter->setPen(QPen(QColor(85, 91, 119), 1));
        painter->setBrush(QColor(43, 47, 67, 228));
        painter->drawRoundedRect(tile, 5, 5);

        const QPixmap icon = ManaSymbolPixmapGenerator::generatePixmap(QString(code), QSize(32, 32));
        if (!icon.isNull()) {
            painter->drawPixmap(QPointF(x + 9, y + 2), icon);
        } else {
            painter->setPen(Qt::white);
            painter->drawText(QRectF(x, y + 2, CellWidth - 3, 30), Qt::AlignCenter, QString(code));
        }

        CounterState *state = stateFor(code);
        const int count = state ? state->getValue() : 0;
        painter->setPen(count > 0 ? QColor(255, 244, 191) : QColor(178, 182, 200));
        const CounterState *well = stateFor(code, EssenceCounter::PoolKind::Well);
        const CounterState *temporary = stateFor(code, EssenceCounter::PoolKind::Temporary);
        const int capacity = well ? well->getValue() : 0;
        const int bonus = temporary ? temporary->getValue() : 0;
        const QString label = QStringLiteral("%1/%2%3").arg(count).arg(capacity).arg(
            bonus ? QStringLiteral("+%1").arg(bonus) : QString());
        painter->drawText(QRectF(x, y + 33, CellWidth - 3, 18), Qt::AlignCenter, label);
    }

    painter->restore();
}

void EssencePoolItem::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    const QChar code = codeAt(event->pos());
    CounterState *available = stateFor(code);
    CounterState *well = stateFor(code, EssenceCounter::PoolKind::Well);
    CounterState *temporary = stateFor(code, EssenceCounter::PoolKind::Temporary);
    if (!available || !well || !temporary || !player->getPlayerInfo()->getLocalOrJudge()) {
        event->ignore();
        return;
    }
    PlayerActions *actions = player->getPlayerActions();
    const bool shift = event->modifiers() & Qt::ShiftModifier;
    const bool control = event->modifiers() & Qt::ControlModifier;
    if (event->button() == Qt::LeftButton && shift) {
        const QString label = code == QChar('N') ? tr("Colorless (N)") :
                              code == QChar('J') ? tr("Jasper (J)") :
                              code == QChar('G') ? tr("Bloodstone (G)") :
                              code == QChar('Q') ? tr("Sunstone (Q)") : tr("Essence %1").arg(code);
        CounterState *target = control ? temporary : well;
        bool accepted = false;
        QWidget *parent = event->widget() ? event->widget()->window() : nullptr;
        const int value = QInputDialog::getInt(parent, tr("Set Essence"),
                                              (control ? tr("Temporary %1:") : tr("Well %1:")).arg(label),
                                              target->getValue(), 0, std::numeric_limits<int>::max(), 1, &accepted);
        if (accepted) {
            actions->actSetCounter(target->getId(), value);
        }
    } else if (event->button() == Qt::LeftButton) {
        actions->actIncrementCounter((control ? temporary : well)->getId(), 1);
    } else if (event->button() == Qt::RightButton) {
        if (available->getValue() > 0) {
            actions->actIncrementCounter(available->getId(), -1);
        }
    } else {
        event->ignore();
        return;
    }
    event->accept();
}

void EssencePoolItem::hoverMoveEvent(QGraphicsSceneHoverEvent *event)
{
    const QChar code = codeAt(event->pos());
    CounterState *state = stateFor(code);
    if (!state) {
        setToolTip(tr("Essence pool — all types start at zero"));
        return;
    }
    const QString name = code == QChar('N') ? tr("Colorless Essence") :
                         code == QChar('J') ? tr("Jasper Essence") :
                         code == QChar('G') ? tr("Bloodstone Essence") :
                         code == QChar('Q') ? tr("Sunstone Essence") : tr("Essence %1").arg(code);
    const CounterState *well = stateFor(code, EssenceCounter::PoolKind::Well);
    const CounterState *temporary = stateFor(code, EssenceCounter::PoolKind::Temporary);
    setToolTip(tr("%1: %2 available / %3 Well, %4 temporary\n"
                  "Left: add Well | Ctrl+Left: temporary | Right: spend | "
                  "Shift+Left: set Well | Ctrl+Shift+Left: set temporary")
                   .arg(name).arg(state->getValue()).arg(well ? well->getValue() : 0)
                   .arg(temporary ? temporary->getValue() : 0));
}
