#include "DialogParts.h"

#include <QDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>

namespace ghostlink::ui {

QLabel *makeHint(const QString &text, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    l->setObjectName(QStringLiteral("hint"));
    l->setWordWrap(true);
    return l;
}

QHBoxLayout *dialogButtons(QDialog *dialog, const QString &okText)
{
    auto *row = new QHBoxLayout;
    row->addStretch();
    auto *cancel = new QPushButton(QObject::tr("Annuler"), dialog);
    auto *ok = new QPushButton(okText, dialog);
    ok->setObjectName(QStringLiteral("primary"));
    ok->setDefault(true);
    QObject::connect(cancel, &QPushButton::clicked, dialog, &QDialog::reject);
    QObject::connect(ok, &QPushButton::clicked, dialog, &QDialog::accept);
    row->addWidget(cancel);
    row->addWidget(ok);
    return row;
}

} // namespace ghostlink::ui
