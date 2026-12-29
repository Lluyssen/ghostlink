#include "Countries.h"

#include <QHash>
#include <QRegularExpression>

namespace ghostlink {

QString countryCodeFromHost(const QString &host)
{
    // Usual CyberGhost pattern: "<id>-<n>-<cc>.cg-dialup.net"
    static const QRegularExpression strict(
        QStringLiteral(R"(^\d+-\d+-([a-z]{2})\.cg-dialup\.net$)"),
        QRegularExpression::CaseInsensitiveOption);
    auto m = strict.match(host.trimmed());
    if (m.hasMatch())
        return m.captured(1).toUpper();

    // Looser fallback: last "-xx." chunk before the domain.
    static const QRegularExpression loose(
        QStringLiteral(R"(-([a-z]{2})\.[^.]+\.[a-z]+$)"),
        QRegularExpression::CaseInsensitiveOption);
    m = loose.match(host.trimmed());
    if (m.hasMatch())
        return m.captured(1).toUpper();
    return {};
}

const QHash<QString, QString> &countryNames()
{
    static const QHash<QString, QString> names = {
        {"AD", "Andorre"}, {"AE", "Émirats arabes unis"}, {"AL", "Albanie"},
        {"AM", "Arménie"}, {"AR", "Argentine"}, {"AT", "Autriche"},
        {"AU", "Australie"}, {"BA", "Bosnie-Herzégovine"}, {"BD", "Bangladesh"},
        {"BE", "Belgique"}, {"BG", "Bulgarie"}, {"BR", "Brésil"},
        {"BS", "Bahamas"}, {"BY", "Biélorussie"}, {"CA", "Canada"},
        {"CH", "Suisse"}, {"CL", "Chili"}, {"CN", "Chine"},
        {"CO", "Colombie"}, {"CR", "Costa Rica"}, {"CY", "Chypre"},
        {"CZ", "Tchéquie"}, {"DE", "Allemagne"}, {"DK", "Danemark"},
        {"DZ", "Algérie"}, {"EE", "Estonie"}, {"EG", "Égypte"},
        {"ES", "Espagne"}, {"FI", "Finlande"}, {"FR", "France"},
        {"GB", "Royaume-Uni"}, {"GE", "Géorgie"}, {"GL", "Groenland"},
        {"GR", "Grèce"}, {"HK", "Hong Kong"}, {"HR", "Croatie"},
        {"HU", "Hongrie"}, {"ID", "Indonésie"}, {"IE", "Irlande"},
        {"IL", "Israël"}, {"IM", "Île de Man"}, {"IN", "Inde"},
        {"IR", "Iran"}, {"IS", "Islande"}, {"IT", "Italie"},
        {"JP", "Japon"}, {"KE", "Kenya"}, {"KH", "Cambodge"},
        {"KR", "Corée du Sud"}, {"KZ", "Kazakhstan"}, {"LI", "Liechtenstein"},
        {"LK", "Sri Lanka"}, {"LT", "Lituanie"}, {"LU", "Luxembourg"},
        {"LV", "Lettonie"}, {"MA", "Maroc"}, {"MC", "Monaco"},
        {"MD", "Moldavie"}, {"ME", "Monténégro"}, {"MK", "Macédoine du Nord"},
        {"MN", "Mongolie"}, {"MO", "Macao"}, {"MT", "Malte"},
        {"MX", "Mexique"}, {"MY", "Malaisie"}, {"NG", "Nigeria"},
        {"NL", "Pays-Bas"}, {"NO", "Norvège"}, {"NZ", "Nouvelle-Zélande"},
        {"PA", "Panama"}, {"PE", "Pérou"}, {"PH", "Philippines"},
        {"PK", "Pakistan"}, {"PL", "Pologne"}, {"PT", "Portugal"},
        {"QA", "Qatar"}, {"RO", "Roumanie"}, {"RS", "Serbie"},
        {"RU", "Russie"}, {"SA", "Arabie saoudite"}, {"SE", "Suède"},
        {"SG", "Singapour"}, {"SI", "Slovénie"}, {"SK", "Slovaquie"},
        {"TH", "Thaïlande"}, {"TR", "Turquie"}, {"TW", "Taïwan"},
        {"UA", "Ukraine"}, {"UK", "Royaume-Uni"}, {"US", "États-Unis"},
        {"UY", "Uruguay"}, {"VE", "Venezuela"}, {"VN", "Viêt Nam"},
        {"ZA", "Afrique du Sud"},
    };
    return names;
}

QString countryName(const QString &code)
{
    const QString key = code.toUpper();
    return countryNames().value(key, key);
}

QString flagEmoji(const QString &code)
{
    QString cc = code.toUpper();
    if (cc == QLatin1String("UK"))
        cc = QStringLiteral("GB");
    if (cc.size() != 2 || !cc[0].isLetter() || !cc[1].isLetter()
        || cc[0].unicode() > 127 || cc[1].unicode() > 127)
        return QString::fromUtf8("🌐");

    const char32_t base = 0x1F1E6; // REGIONAL INDICATOR SYMBOL LETTER A
    const char32_t chars[2] = {
        base + static_cast<char32_t>(cc[0].unicode() - 'A'),
        base + static_cast<char32_t>(cc[1].unicode() - 'A'),
    };
    return QString::fromUcs4(chars, 2);
}

} // namespace ghostlink
