// growth_calculator.h -- T attribute points by level L, on a curve (docs/gameplay/13 §4.3): the table as it is typed, given
// to the test player or saved as the game's own (data/stats.json levelUp "points").
#pragma once
#include "battle_data.h"   // bed::sHooks

#include <QGroupBox>

#include <vector>

class QDoubleSpinBox;
class QLabel;
class QSpinBox;
class QTableWidget;

namespace bed {

class cGrowthCalculator : public QGroupBox {
public:
    cGrowthCalculator(const QString& l_oDataDir, const sHooks& l_oHooks, QWidget* l_pParent = nullptr);
    std::function<void(int, int)> m_fnApply;   // "Apply to the test player": the level and the points
    // the table for (total, level, k), as shown
    std::vector<int> f_Calculate(int l_iTotal, int l_iLevel, double l_dK);

private:
    bool f_Save();                             // data/stats.json, after a question
    QString m_oDataDir;
    sHooks m_oHooks;
    QSpinBox* m_pTotal = nullptr;
    QSpinBox* m_pLevel = nullptr;
    QDoubleSpinBox* m_pShape = nullptr;
    QTableWidget* m_pTable = nullptr;
    QLabel* m_pSum = nullptr;
};

}  // namespace bed
