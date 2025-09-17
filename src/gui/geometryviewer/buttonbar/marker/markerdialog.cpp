/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "markerdialog.hpp"
#include "ui_markerdialog.h"

#include <set>
#include <QDebug>
#include <QLine>
#include <QColorDialog>
#include <QCheckBox>
#include <QTimer>

#include "core/utils/message.hpp"
#include "gui/geometryviewer/buttonbar/marker/marker.hpp"
#include "gui/settings.hpp"

namespace {

constexpr int COLUMN_NAME = 0;
constexpr int COLUMN_X = 1;
constexpr int COLUMN_Y = 2;
constexpr int COLUMN_Z = 3;
constexpr int COLUMN_R = 4;
constexpr int COLUMN_VISIBLE = 5;
constexpr int COLUMN_COLOR = 6;
//constexpr int MAX_COLUMN_COUNT = 6;

double getValidDouble(const QString &str)
{
    bool ok = false;
    double val = str.toDouble(&ok);
    if(!ok)  throw QString ("\"") + str + "\" is not a valid number, IGNORED.";
    return val;
}

}  // end anonymous namespace





MarkerDialog::MarkerDialog(const std::vector<MarkerData> &markers, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::MarkerDialog), uncheckAll_(true)
{
    ui->setupUi(this);
    ui->tableWidget->setColumnHidden(COLUMN_NAME, true);
    ui->tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    connect(ui->tableWidget, &QTableWidget::itemPressed, this, [=](QTableWidgetItem *item)
    {
        if(item->column() == COLUMN_COLOR) {
            auto color = QColorDialog::getColor(item->background().color(), this, tr("Select marker color"), QColorDialog::ShowAlphaChannel);
            if(color.isValid()) item->setBackground(QBrush(color));
        }
    });
    for(const auto &mk: markers) insertLine(mk);
    ui->tableWidget->selectRow(0);
    this->loadFont();
}

MarkerDialog::~MarkerDialog() {delete ui;}



std::vector<MarkerData> MarkerDialog::getMarkers() const
{
    std::vector<MarkerData> markers;
    markers.reserve(ui->tableWidget->rowCount());
    for(int i = 0; i < ui->tableWidget->rowCount(); ++i) {
        try{
            QString name = ui->tableWidget->item(i, COLUMN_NAME)->text();
            double x = getValidDouble(ui->tableWidget->item(i, COLUMN_X)->text());
            double y = getValidDouble(ui->tableWidget->item(i, COLUMN_Y)->text());
            double z = getValidDouble(ui->tableWidget->item(i, COLUMN_Z)->text());
            double r = getValidDouble(ui->tableWidget->item(i, COLUMN_R)->text());
            bool v = ui->tableWidget->item(i, COLUMN_VISIBLE)->checkState() == Qt::Checked;
            auto col = std::make_shared<QColor>(ui->tableWidget->item(i, COLUMN_COLOR)->background().color());
            if(!col->isValid()) throw QString("Color is invalid, IGNORED");
            markers.emplace_back(name, x, y, z, r, v, col);
            markers.back().actor();
        } catch (QString &str) {
            mWarning() << "At row = " << i << ", " << str;
            continue;
        }
    }
    return markers;
}

void MarkerDialog::insertLine(const MarkerData &marker)
{
    int rowCount = ui->tableWidget->rowCount();
    ui->tableWidget->insertRow(rowCount);
    ui->tableWidget->setItem(rowCount, COLUMN_NAME, new QTableWidgetItem(marker.name()));
    ui->tableWidget->setItem(rowCount, COLUMN_X, new QTableWidgetItem(QString::number(marker.x())));
    ui->tableWidget->setItem(rowCount, COLUMN_Y, new QTableWidgetItem(QString::number(marker.y())));
    ui->tableWidget->setItem(rowCount, COLUMN_Z, new QTableWidgetItem(QString::number(marker.z())));
    ui->tableWidget->setItem(rowCount, COLUMN_R, new QTableWidgetItem(QString::number(marker.r())));
    ui->tableWidget->setItem(rowCount, COLUMN_VISIBLE, new QTableWidgetItem(""));
    bool state = marker.visible() == true;
    ui->tableWidget->item(rowCount, COLUMN_VISIBLE)->setCheckState(state ? Qt::Checked : Qt::Unchecked);
    auto colorItem = new QTableWidgetItem("");
    colorItem->setBackground(QBrush(*marker.color().get()));
    colorItem->setFlags(colorItem->flags() & ~Qt::ItemIsSelectable & ~Qt::ItemIsEditable);
    ui->tableWidget->setItem(rowCount, COLUMN_COLOR, colorItem);
    ui->tableWidget->selectRow(ui->tableWidget->rowCount()-1);
}

void MarkerDialog::addNewLine()
{
    insertLine(MarkerData());
}

void MarkerDialog::cleanAll()
{
    //ui->tableWidget->clear(); これやるとhorizontalHeaderまでクリアされるからだめ
    int currentRowCount = ui->tableWidget->rowCount();
    for(int i = 0; i < currentRowCount; ++i) ui->tableWidget->removeRow(0);
}

// 選択された行を削除
void MarkerDialog::removeSelectedRows()
{
    QList<QTableWidgetItem*> itemList = ui->tableWidget->selectedItems();
    std::set<int> selectedRows;
    for(const auto &item: itemList) selectedRows.insert(item->row());

    for(auto it = selectedRows.rbegin(); it != selectedRows.rend(); ++it) {
        ui->tableWidget->removeRow(*it);
    }
    ui->tableWidget->selectRow(ui->tableWidget->rowCount()-1);
}

void MarkerDialog::checkOrUncheckAll()
{
    auto state = uncheckAll_ ? Qt::Unchecked : Qt::Checked;
    for(auto i = 0; i < ui->tableWidget->rowCount(); ++i) {
        ui->tableWidget->item(i, COLUMN_VISIBLE)->setCheckState(state);
    }
    uncheckAll_ = !uncheckAll_;
}

void MarkerDialog::loadFont()
{
    std::vector<QWidget*> editorWidgets{
        ui->tableWidget
    };
    std::vector<QWidget*> uiWidgets{
        ui->pushButton, ui->pushButtonAdd, ui->pushButtonCleanAll, ui->pushButtonRemoveSelected,
        ui->tableWidget->horizontalHeader(),
    };
    const QFont &uiFont = settings::loadUiFont();
    const QFont &edFont = settings::loadEditorFont();
    for(auto &wid: uiWidgets) wid->setFont(uiFont);
    for(auto &wid: editorWidgets) wid->setFont(edFont);
}



