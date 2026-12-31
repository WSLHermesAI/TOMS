// property_panel.cpp -- see property_panel.h.
#include "property_panel.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include <cmath>

namespace cined {
namespace {

ojson f_Get(const ojson& l_jIn, const std::string& l_strKey) {   // "text.en" too
    const size_t l_nDot = l_strKey.find('.');
    const std::string l_strFirst = l_strKey.substr(0, l_nDot);
    if (!l_jIn.is_object() || !l_jIn.contains(l_strFirst)) return ojson();
    return l_nDot == std::string::npos ? l_jIn[l_strFirst] : f_Get(l_jIn[l_strFirst], l_strKey.substr(l_nDot + 1));
}

QString f_Shown(const ojson& l_jV) {
    if (l_jV.is_null()) return QString();
    if (l_jV.is_string()) return QString::fromStdString(l_jV.get<std::string>());
    if (l_jV.is_number_float()) return QString::number(l_jV.get<double>(), 'g', 6);
    if (l_jV.is_array()) {
        QStringList l_vAll;
        for (const auto& l_jE : l_jV) l_vAll << f_Shown(l_jE);
        return l_vAll.join(QStringLiteral(", "));
    }
    return QString::fromStdString(l_jV.dump());
}

double f_Tidy(double l_dV) { return std::round(l_dV * 1000.0) / 1000.0; }

bool f_FromText(eField l_eKind, const QString& l_oText, ojson& l_jOut) {   // false: not such a value yet (still typing)
    const QString l_oT = l_oText.trimmed();
    l_jOut = ojson();
    if (l_oT.isEmpty()) return true;
    bool l_bOk = true;
    if (l_eKind == eField::Whole) l_jOut = l_oT.toInt(&l_bOk);
    else if (l_eKind == eField::Number) l_jOut = f_Tidy(l_oT.toDouble(&l_bOk));
    else if (l_eKind == eField::Names || l_eKind == eField::Point || l_eKind == eField::Pair) {
        l_jOut = ojson::array();
        for (const QString& l_oPart : l_oT.split(QLatin1Char(','), Qt::SkipEmptyParts)) {
            if (l_eKind == eField::Names) l_jOut.push_back(l_oPart.trimmed().toStdString());
            else { bool l_bNumber = false; l_jOut.push_back(f_Tidy(l_oPart.trimmed().toDouble(&l_bNumber))); l_bOk = l_bOk && l_bNumber; }
        }
        if (l_eKind == eField::Point) l_bOk = l_bOk && l_jOut.size() == 3;
        if (l_eKind == eField::Pair) l_bOk = l_bOk && l_jOut.size() == 2;
    } else l_jOut = l_oText.toStdString();
    return l_bOk;
}

}  // namespace

cPropertyPanel::cPropertyPanel(QWidget* l_pParent) : QWidget(l_pParent) {
    auto* l_pV = new QVBoxLayout(this);
    l_pV->setContentsMargins(4, 4, 4, 4);
    m_pTitle = new QLabel();
    m_pTitle->setWordWrap(true);
    m_pTitle->setStyleSheet(QStringLiteral("font-weight: bold;"));
    l_pV->addWidget(m_pTitle);
    auto* l_pScroll = new QScrollArea();
    l_pScroll->setWidgetResizable(true);
    m_pForm = new QWidget();
    m_pRows = new QFormLayout(m_pForm);
    l_pScroll->setWidget(m_pForm);
    l_pV->addWidget(l_pScroll, 3);
    l_pV->addWidget(new QLabel(tr("All of it as text (answers, monsters, plays, story actions):")));
    m_pText = new QPlainTextEdit();
    m_pText->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    m_pText->setFont(QFont(QStringLiteral("Consolas"), 9));
    l_pV->addWidget(m_pText, 2);
    m_pApply = new QPushButton(tr("Apply the text"));
    m_pApply->setObjectName(QStringLiteral("applyText"));
    m_pApply->setEnabled(false);
    l_pV->addWidget(m_pApply);
    connect(m_pText, &QPlainTextEdit::textChanged, this, [this] { if (!m_bFilling) m_pApply->setEnabled(!ojson::parse(m_pText->toPlainText().toStdString(), nullptr, false).is_discarded()); });
    connect(m_pApply, &QPushButton::clicked, this, [this] {
        const ojson l_jV = ojson::parse(m_pText->toPlainText().toStdString(), nullptr, false);
        if (!l_jV.is_discarded() && m_fnWhole) m_fnWhole(l_jV);
    });
}

QWidget* cPropertyPanel::f_Box(const QString& l_oKey) const { return m_pForm->findChild<QWidget*>(l_oKey); }

void cPropertyPanel::f_Show(const QString& l_oKey, const QString& l_oTitle, const ojson& l_jValue, const std::vector<sField>& l_vFields) {
    QStringList l_vShape{l_oKey};
    for (const sField& l_oF : l_vFields) l_vShape << QString::fromLatin1(l_oF.m_pszKey) << l_oF.m_oLabel << l_oF.m_vOptions;
    m_oKey = l_oKey;
    m_jValue = l_jValue;
    m_pTitle->setText(l_oTitle);
    m_bFilling = true;
    if (l_vShape != m_vShape) { m_vShape = l_vShape; f_Build(l_vFields); }
    f_Fill();
    m_bFilling = false;
}

void cPropertyPanel::f_Fill() {
    for (const auto& l_fnOne : m_vFill) l_fnOne();
    if (!m_pText->hasFocus()) m_pText->setPlainText(m_jValue.is_null() ? QString() : QString::fromStdString(m_jValue.dump(1)));
    m_pText->setEnabled(!m_jValue.is_null());
    if (!m_pText->hasFocus()) m_pApply->setEnabled(false);
}

void cPropertyPanel::f_Build(const std::vector<sField>& l_vFields) {
    m_vFill.clear();
    while (m_pRows->rowCount() > 0) {   // (not deleted at once: one of them may be telling the change that brought us here)
        const QFormLayout::TakeRowResult l_oRow = m_pRows->takeRow(0);
        for (QLayoutItem* l_pItem : {l_oRow.labelItem, l_oRow.fieldItem}) {
            if (!l_pItem) continue;
            if (QWidget* l_pW = l_pItem->widget()) {
                l_pW->setObjectName(QString());
                for (QWidget* l_pIn : l_pW->findChildren<QWidget*>()) l_pIn->setObjectName(QString());
                l_pW->hide();
                l_pW->deleteLater();
            }
            delete l_pItem;
        }
    }
    for (const sField& l_oF : l_vFields) {
        const char* l_pszKey = l_oF.m_pszKey;
        const eField l_eKind = l_oF.m_eKind;
        QWidget* l_pBox = nullptr;
        if (l_eKind == eField::Flag) {
            auto* l_pC = new QCheckBox();
            connect(l_pC, &QCheckBox::toggled, this, [this, l_pszKey](bool l_bOn) { f_Tell(l_pszKey, l_bOn ? ojson(true) : ojson()); });
            m_vFill.push_back([this, l_pC, l_pszKey] { const ojson l_jV = f_Get(m_jValue, l_pszKey); l_pC->setChecked(l_jV.is_boolean() && l_jV.get<bool>()); });
            l_pBox = l_pC;
        } else if (l_eKind == eField::LongText) {
            auto* l_pT = new QPlainTextEdit();
            l_pT->setFixedHeight(64);
            l_pT->setTabChangesFocus(true);
            connect(l_pT, &QPlainTextEdit::textChanged, this, [this, l_pT, l_pszKey] { f_Tell(l_pszKey, l_pT->toPlainText().toStdString()); });
            m_vFill.push_back([this, l_pT, l_pszKey] { const QString l_oV = f_Shown(f_Get(m_jValue, l_pszKey)); if (l_pT->toPlainText() != l_oV) l_pT->setPlainText(l_oV); });
            l_pBox = l_pT;
        } else if (l_eKind == eField::Pick) {
            auto* l_pC = new QComboBox();
            l_pC->setEditable(true);
            l_pC->setInsertPolicy(QComboBox::NoInsert);
            l_pC->setMinimumContentsLength(12);
            l_pC->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
            l_pC->addItem(QString());
            l_pC->addItems(l_oF.m_vOptions);
            connect(l_pC, &QComboBox::currentTextChanged, this, [this, l_pszKey](const QString& l_oT) { f_Tell(l_pszKey, l_oT.isEmpty() ? ojson() : ojson(l_oT.toStdString())); });
            m_vFill.push_back([this, l_pC, l_pszKey] { const QString l_oV = f_Shown(f_Get(m_jValue, l_pszKey)); if (l_pC->currentText() != l_oV) l_pC->setCurrentText(l_oV); });
            l_pBox = l_pC;
        } else {
            auto* l_pL = new QLineEdit();
            if (l_eKind == eField::Names) l_pL->setPlaceholderText(l_oF.m_vOptions.join(QStringLiteral(", ")));
            if (l_eKind == eField::Point) l_pL->setPlaceholderText(QStringLiteral("x, y, z"));
            connect(l_pL, &QLineEdit::textEdited, this, [this, l_pL, l_pszKey, l_eKind](const QString& l_oT) {
                ojson l_jV;
                const bool l_bOk = f_FromText(l_eKind, l_oT, l_jV);
                l_pL->setStyleSheet(l_bOk ? QString() : QStringLiteral("color: #d04030;"));
                if (l_bOk) f_Tell(l_pszKey, l_jV);
            });
            m_vFill.push_back([this, l_pL, l_pszKey] { if (!l_pL->hasFocus()) { l_pL->setText(f_Shown(f_Get(m_jValue, l_pszKey))); l_pL->setStyleSheet(QString()); } });
            l_pBox = l_pL;
            if (l_eKind == eField::Color) {
                auto* l_pRow = new QWidget();
                auto* l_pH = new QHBoxLayout(l_pRow);
                l_pH->setContentsMargins(0, 0, 0, 0);
                auto* l_pButton = new QPushButton(QStringLiteral("..."));
                l_pButton->setFixedWidth(30);
                connect(l_pButton, &QPushButton::clicked, this, [this, l_pszKey] {
                    const QColor l_oC = QColorDialog::getColor(QColor(f_Shown(f_Get(m_jValue, l_pszKey))), this);
                    if (l_oC.isValid()) f_Tell(l_pszKey, l_oC.name().toStdString());
                });
                l_pH->addWidget(l_pL, 1);
                l_pH->addWidget(l_pButton);
                l_pL->setObjectName(QString::fromLatin1(l_pszKey));
                l_pRow->setToolTip(l_oF.m_oTip);
                m_pRows->addRow(l_oF.m_oLabel, l_pRow);
                continue;
            }
        }
        l_pBox->setObjectName(QString::fromLatin1(l_pszKey));
        l_pBox->setToolTip(l_oF.m_oTip);
        m_pRows->addRow(l_oF.m_oLabel, l_pBox);
    }
}

}  // namespace cined
