/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef CUTCELLSDIALOG_HPP
#define CUTCELLSDIALOG_HPP

#include <array>
#include <memory>
#include <QCheckBox>
#include <QDialog>
#include <QLineEdit>
#include <QRadioButton>

#include "core/geometry/cell/boundingbox.hpp"

namespace Ui {
class CutCellsDialog;
}

class CellCutter;
class PlaneInfo;

// 補助平面の方向別にwidget類をまとめた構造体
struct PlaneWidget {
    PlaneWidget(QCheckBox* cb, QLineEdit* le, std::array<QRadioButton*, 3> rbs)
        :check_(cb), posEdit_(le), sideButtons_(rbs)
    {}
    PlaneWidget(){}
    QCheckBox* check_;
    QLineEdit* posEdit_;
    std::array<QRadioButton*, 3> sideButtons_;
};

class CutCellsDialog : public QDialog
{
    Q_OBJECT

public:
    CutCellsDialog(const CellCutter &cutter, const geom::BoundingBox &bb, QWidget *parent = nullptr);
    ~CutCellsDialog();
    CellCutter getCellCutter() const;


private:
    Ui::CutCellsDialog *ui;
    const geom::BoundingBox bb_; // 現在表示中の領域
    std::array<PlaneWidget, 3> planeWidgetSet_;
    std::array<QLineEdit*, 6> boxLineEdits_;

private slots:
    void onOkButtonPressed();
    void loadFont();
};

#endif // CUTCELLSDIALOG_HPP
