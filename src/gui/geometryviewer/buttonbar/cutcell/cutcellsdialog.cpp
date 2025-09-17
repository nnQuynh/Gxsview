/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "cutcellsdialog.hpp"
#include "ui_cutcellsdialog.h"

#include <QDebug>
#include <QTimer>
#include "core/math/nvector.hpp"
#include "core/utils/message.hpp"
#include "gui/geometryviewer/planeinfo.hpp"
#include "gui/geometryviewer/cellcutter.hpp"
#include "gui/settings.hpp"

namespace {

PlaneInfo createPlaneInfo(const PlaneWidget pwid, const math::Vector<3> &vec)
{
    bool ok = false;
    double pos = pwid.posEdit_->text().toDouble(&ok);
    if(!ok) throw std::invalid_argument(pwid.posEdit_->text().toStdString() + " is not a number");
    int side = pwid.sideButtons_.at(0)->isChecked() ? 0 : pwid.sideButtons_.at(1)->isChecked() ? -1 : 1;
    return PlaneInfo(pwid.check_->isChecked(), vec, pos, side);
}


}  // end anonymous namespace


CutCellsDialog::CutCellsDialog(const CellCutter &cutter, const geom::BoundingBox &bb, QWidget *parent)
    :QDialog(parent),
      ui(new Ui::CutCellsDialog), bb_(bb)
{
    using barray3 = std::array<QRadioButton*, 3>;
    ui->setupUi(this);
    // 初期設定
    planeWidgetSet_ = std::array<PlaneWidget, 3>{
        PlaneWidget(ui->checkBoxX, ui->lineEditPosX, barray3{ui->radioButtonNoneX, ui->radioButtonMinusX, ui->radioButtonPlusX}),
        PlaneWidget(ui->checkBoxY, ui->lineEditPosY, barray3{ui->radioButtonNoneY, ui->radioButtonMinusY, ui->radioButtonPlusY}),
        PlaneWidget(ui->checkBoxZ, ui->lineEditPosZ, barray3{ui->radioButtonNoneZ, ui->radioButtonMinusZ, ui->radioButtonPlusZ})};
    boxLineEdits_ = std::array<QLineEdit*, 6>{
                ui->lineEditCorner1x, ui->lineEditCorner1y, ui->lineEditCorner1z,
                ui->lineEditCorner2x, ui->lineEditCorner2y, ui->lineEditCorner2z
    };


    auto xyzPlaneInfo = cutter.xyzPlaneInfo();
    for(size_t i = 0; i < xyzPlaneInfo.size(); ++i) {
        const PlaneInfo &plInfo = xyzPlaneInfo.at(i);
        PlaneWidget &plwidget = planeWidgetSet_.at(i);
        int index = 0;
        if(xyzPlaneInfo.at(i).cutting < 0) {
            index = 1;
        } else if (xyzPlaneInfo.at(i).cutting > 0) {
            index = 2;
        }
        plwidget.check_->setChecked(plInfo.visible);
        plwidget.posEdit_->setText(QString::number(plInfo.pos));
        plwidget.sideButtons_.at(index)->setChecked(true);
    }

    if(cutter.cuttingBox()) {
        ui->groupBoxCuttingBox->setChecked(true);
        double bd[6];
        cutter.cuttingBox()->GetBounds(bd);
        ui->lineEditCorner1x->setText(QString::number(bd[0]));
        ui->lineEditCorner2x->setText(QString::number(bd[1]));
        ui->lineEditCorner1y->setText(QString::number(bd[2]));
        ui->lineEditCorner2y->setText(QString::number(bd[3]));
        ui->lineEditCorner1z->setText(QString::number(bd[4]));
        ui->lineEditCorner2z->setText(QString::number(bd[5]));
    }

    this->loadFont();
}

CutCellsDialog::~CutCellsDialog() {delete ui;}



template <class T>
std::pair<T, T> ascendantPair(const std::pair<T, T> &p)
{
    return (p.first > p.second) ? std::make_pair(p.second, p.first) : p;
}

std::pair<double, double> getAscendantPair(QLineEdit* le1, QLineEdit *le2)
{
    auto p = std::make_pair(le1->text().toDouble(), le2->text().toDouble());
    return p.first <= p.second ? p : std::make_pair(p.second, p.first);
}

CellCutter CutCellsDialog::getCellCutter() const
{
    using Vec3 = math::Vector<3>;

    std::array<double, 6> range{1,-1, 1, -1, 1, -1};  // 無効なrangeで初期化

    if(ui->groupBoxCuttingBox->isChecked()) {
        auto xpair = getAscendantPair(ui->lineEditCorner1x, ui->lineEditCorner2x);
        auto ypair = getAscendantPair(ui->lineEditCorner1y, ui->lineEditCorner2y);
        auto zpair = getAscendantPair(ui->lineEditCorner1z, ui->lineEditCorner2z);
        range = {xpair.first, xpair.second, ypair.first, ypair.second, zpair.first, zpair.second};
    }

    CellCutter cc(
                std::array<PlaneInfo, 3>{
                          createPlaneInfo(planeWidgetSet_.at(0), Vec3{1,0,0}),
                          createPlaneInfo(planeWidgetSet_.at(1), Vec3{0,1,0}),
                          createPlaneInfo(planeWidgetSet_.at(2), Vec3{0,0,1}),
                },
                bb_,
                range
           );
    return cc;
}



#include <sstream>
#include "core/utils/string_utils.hpp"
#include "gui/subdialog/messagebox.hpp"
void CutCellsDialog::onOkButtonPressed()
{
    for(size_t i = 0; i < planeWidgetSet_.size(); ++i) {
        auto plset = planeWidgetSet_.at(i);
        if(plset.check_->isChecked()) {
            try {
                utils::stringTo<double>(plset.posEdit_->text().toStdString());
            } catch (std::exception &e) {
                (void) e;
                std::stringstream ss;
                ss << tr("Entry for the aux plane position is not a valid number. string = ").toStdString()
                   << plset.posEdit_->text().toStdString();
                GMessageBox::warning(this, tr("Invalid number"), QString::fromStdString(ss.str()), true, false);
                return;
            }
        }
    }
    if(ui->groupBoxCuttingBox->isChecked()) {
        for(const auto& lineEdit: boxLineEdits_) {
            try {
                utils::stringTo<double>(lineEdit->text().toStdString());
            } catch (std::exception &e) {
                (void) e;
                std::stringstream ss;
                ss << tr("Entry for the chopping box is not a valid number. string = ").toStdString()
                   << lineEdit->text().toStdString();
                GMessageBox::warning(this, tr("Invalid number"), QString::fromStdString(ss.str()), true, false);
                return;
            }
        }
    }
    QDialog::accept();
}

void CutCellsDialog::loadFont()
{
    std::vector<QWidget*> uiWidgets{
        ui->groupBoxPlanes, ui->groupBoxCuttingBox,
    };
    std::vector<QWidget*> edWidgets{
        ui->lineEditPosX, ui->lineEditPosY, ui->lineEditPosZ,
        ui->lineEditCorner1x, ui->lineEditCorner1y, ui->lineEditCorner1z,
        ui->lineEditCorner2x, ui->lineEditCorner2y, ui->lineEditCorner2z
    };
    const QFont &uiFont = settings::loadUiFont();
    const QFont &edFont = settings::loadEditorFont();
    for(auto &wid: uiWidgets) wid->setFont(uiFont);
    for(auto &wid: edWidgets) wid->setFont(edFont);
}
