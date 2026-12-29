#pragma once

#include <QString>

class QDialog;
class QHBoxLayout;
class QLabel;
class QWidget;

// Building blocks shared by the dialogs.
namespace ghostlink::ui {

// Small grey explanatory text.
QLabel *makeHint(const QString &text, QWidget *parent);

// "Cancel" + primary button row, wired to reject() / accept().
QHBoxLayout *dialogButtons(QDialog *dialog, const QString &okText);

} // namespace ghostlink::ui
