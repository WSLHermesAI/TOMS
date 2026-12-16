// bed_text.cpp -- see bed_text.h.
#include "bed_text.h"

#include <QByteArray>
#include <QFile>
#include <QIODevice>

namespace bed {

QString f_ReadText(const QString& l_oPath) {
    QFile l_oF(l_oPath);
    return l_oF.open(QIODevice::ReadOnly) ? QString::fromUtf8(l_oF.readAll()) : QString();
}

bool f_WriteText(const QString& l_oPath, const QString& l_oText) {
    QFile l_oF(l_oPath);
    if (!l_oF.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    const QByteArray l_oB = l_oText.toUtf8();
    return l_oF.write(l_oB) == l_oB.size();
}

bool f_Parse(const QString& l_oText, ojson& l_jOut) {
    l_jOut = ojson::parse(l_oText.toStdString(), nullptr, false);
    return !l_jOut.is_discarded();
}

}  // namespace bed
