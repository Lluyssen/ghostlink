#pragma once

#include <QHash>
#include <QString>

namespace ghostlink {

// Extracts the ISO 3166-1 alpha-2 country code from a CyberGhost OpenVPN
// host name such as "87-1-fr.cg-dialup.net". Returns an empty string when
// no code can be found. The result is always upper case.
QString countryCodeFromHost(const QString &host);

// ISO code -> French name table ("UK" is an alias of "GB").
const QHash<QString, QString> &countryNames();

// French display name for an ISO country code ("FR" -> "France").
// Unknown codes are returned unchanged.
QString countryName(const QString &code);

// Unicode regional-indicator flag for an ISO country code ("FR" -> 🇫🇷).
// Returns a globe symbol when the code is not two ASCII letters.
QString flagEmoji(const QString &code);

} // namespace ghostlink
