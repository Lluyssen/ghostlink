#include "LocationRow.h"

#include "Html.h"
#include "core/Countries.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QVBoxLayout>

namespace ghostlink {

using ui::makeLabel;

LocationRow::LocationRow(const Target &target, const QString &title, const QString &subtitle,
                         bool favorite, bool withCitiesButton, QWidget *parent)
    : QWidget(parent)
    , m_target(target)
{
    setAttribute(Qt::WA_TranslucentBackground);
    auto *lay = new QHBoxLayout(this);
    lay->setContentsMargins(12, 9, 8, 9);
    lay->setSpacing(12);

    auto *flag = new QLabel(flagEmoji(target.countryCode), this);
    QFont f(ui::emojiFont());
    f.setPointSize(target.isCountry() ? 17 : 13);
    flag->setFont(f);
    flag->setFixedWidth(30);
    flag->setAlignment(Qt::AlignCenter);

    auto *texts = new QVBoxLayout;
    texts->setSpacing(0);
    texts->addWidget(makeLabel(title, "rowTitle", this));
    if (!subtitle.isEmpty())
        texts->addWidget(makeLabel(subtitle, "rowSub", this));

    m_badge = makeLabel(QString(), "badge", this);
    m_badge->hide();

    auto *star = new QToolButton(this);
    star->setObjectName(QStringLiteral("star"));
    star->setCheckable(true);
    star->setChecked(favorite);
    star->setText(QStringLiteral("★"));
    star->setToolTip(tr("Favori"));
    connect(star, &QToolButton::clicked, this, [this] { emit favoriteClicked(m_target); });

    lay->addWidget(flag);
    lay->addLayout(texts, 1);
    lay->addWidget(m_badge);
    lay->addWidget(star);

    if (withCitiesButton) {
        auto *chevron = new QToolButton(this);
        chevron->setObjectName(QStringLiteral("chevron"));
        chevron->setText(QStringLiteral("›"));
        chevron->setToolTip(tr("Choisir une ville"));
        connect(chevron, &QToolButton::clicked, this,
                [this] { emit citiesClicked(m_target.countryCode); });
        lay->addWidget(chevron);
    }
}

void LocationRow::setBadge(const QString &text)
{
    m_badge->setText(text);
    m_badge->setVisible(!text.isEmpty());
}

} // namespace ghostlink
