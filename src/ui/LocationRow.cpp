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
    lay->setContentsMargins(12, 8, 8, 8);
    lay->setSpacing(12);

    auto *flag = makeLabel(flagEmoji(target.countryCode), target.isCountry() ? "flag" : "flagSmall", this);
    flag->setFixedWidth(24);
    flag->setAlignment(Qt::AlignCenter);

    auto *texts = new QVBoxLayout;
    texts->setSpacing(2);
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
    if (target.isCountry()) {
        // Signature: the ISO code as a small mono keycap.
        auto *code = makeLabel(target.countryCode, "code", this);
        code->setAlignment(Qt::AlignCenter);
        lay->addWidget(code);
    }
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
