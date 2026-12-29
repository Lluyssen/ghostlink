#pragma once

#include "core/Locations.h"

#include <QString>

class QLabel;
class QWidget;

// Small helpers shared by the widgets.
namespace ghostlink::ui {

// Colour emoji font used for flags (Qt does not always fall back to it).
QString emojiFont();

// Flag of a country as rich text.
QString flagHtml(const QString &countryCode);

// "🇫🇷 Paris, France" (rich text). Empty for an invalid target.
QString locationHtml(const Target &t, bool withFlag = true);

// QLabel with an object name used by the style sheet.
QLabel *makeLabel(const QString &text, const char *objectName, QWidget *parent);

} // namespace ghostlink::ui
