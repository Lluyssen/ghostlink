#pragma once

#include "core/Locations.h"

#include <QWidget>

class QLabel;

namespace ghostlink {

// One line of the location list: flag, name, optional subtitle,
// "connected" badge, favourite star and, for countries, a city chevron.
class LocationRow : public QWidget
{
    Q_OBJECT
public:
    LocationRow(const Target &target, const QString &title, const QString &subtitle,
                bool favorite, bool withCitiesButton, QWidget *parent = nullptr);

    const Target &target() const { return m_target; }
    void setBadge(const QString &text); // empty hides it

signals:
    void favoriteClicked(const ghostlink::Target &target);
    void citiesClicked(const QString &countryCode);

private:
    Target m_target;
    QLabel *m_badge;
};

} // namespace ghostlink
