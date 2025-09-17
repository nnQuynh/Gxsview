/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "customcellpanetreewidget.hpp"

#include <memory>
#include <QAction>
#include <QEvent>
#include <QLabel>
#include <QList>
#include <QMenu>
#include <QMouseEvent>
#include <QString>
#include <QWidgetAction>
#include <QSlider>

#include <QVBoxLayout>
#include <QHeaderView>

#include "core/utils/message.hpp"
#include "gui/config/guiconfig.hpp"
#include "gui/settings.hpp"
#include "gui/geometryviewer/opacityslider.hpp"
#include "gui/geometryviewer/cellpane/cellpane.hpp"
#include "gui/geometryviewer/cellobject.hpp"

namespace {
// 親itemノードのチェック状態を決定する。
//子ノード全てがcheckedならchecked, 全てがuncheckedならunchecked、それ以外ならpartially
void setParentState(QTreeWidgetItem *item)
{
    bool allChecked = true, allUnchecked = true;
    for(int i = 0; i < item->childCount(); ++i) {
        Qt::CheckState state;
        if(item->child(i)->childCount() == 0 ) {
            state = item->child(i)->checkState(CellTreeWidget::TERM_CHECKBOX_COLUMN);
        } else {
            state = item->child(i)->checkState(CellTreeWidget::PARENT_CHECKBOX_COLUMN);
        }
        allChecked = allChecked && state == Qt::Checked;
        allUnchecked = allUnchecked && state == Qt::Unchecked;
    }
    if(allChecked) {
        item->setCheckState(CellTreeWidget::PARENT_CHECKBOX_COLUMN, Qt::Checked);
    } else if(allUnchecked) {
        item->setCheckState(CellTreeWidget::PARENT_CHECKBOX_COLUMN, Qt::Unchecked);
    } else {
        item->setCheckState(CellTreeWidget::PARENT_CHECKBOX_COLUMN, Qt::PartiallyChecked);
    }
    // 親ノードにも伝搬させる
    if(item->parent()) setParentState(item->parent());
}

// VC++ではunordere_set::mergeがコンパイルできないので回避
template <class T>
void MergeHashSet(std::unordered_set<T> &s1, std::unordered_set<T> &&s2)
{
#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
    for(auto &&element: s2) {
        s1.emplace(element);
    }
#else
    s1.merge(s2);
#endif
}

// childを持っている場合末端のitemを集めてくる
std::unordered_set<QTreeWidgetItem*> GetTerminalItem(QTreeWidgetItem* item)
{
    auto numChildren = item->childCount();
    if(numChildren == 0) return std::unordered_set<QTreeWidgetItem*>{item};

    std::unordered_set<QTreeWidgetItem*> retItems;
    for(int i = 0; i < numChildren; ++i) {
//        retItems.merge(GetTerminalItem(item->child(i)));
        MergeHashSet(retItems, GetTerminalItem(item->child(i)));
    }
    return retItems;
}
std::unordered_set<QTreeWidgetItem*> GetTerminalItem(QList<QTreeWidgetItem*> items)
{
    std::unordered_set<QTreeWidgetItem*> retItems;
//    for (auto &item: items) retItems.merge(GetTerminalItem(item));
    for(int i = 0; i < items.size(); ++i) {
        MergeHashSet(retItems, GetTerminalItem(items.at(i)));
    }
    return retItems;
}
}  // end anonymous namespace




CellTreeWidget::CellTreeWidget(QWidget *parent, const std::unordered_map<std::string, CellObject> *cellObjMap)
    : QTreeWidget(parent), cellObjMap_(cellObjMap)
{
    qRegisterMetaType<QList<QTreeWidgetItem*>>("QList<QTreeWidgetItem*>");

    // ↓これがないと状態復元時にヘッダ部分だけフォントが適用されない。
    this->header()->setFont(settings::loadUiFont());
    connect(this, &QTreeWidget::itemChanged, this, &CellTreeWidget::handleItemChanged);
}

void CellTreeWidget::mousePressEvent(QMouseEvent *ev)
{
    QTreeWidget::mousePressEvent(ev);
    if(ev->button() != Qt::RightButton) return;

    QList<QTreeWidgetItem*> items = this->selectedItems();
    if(items.isEmpty()) return;

    // If right click with selecting items, display check/unchek small menu.
    // ############### 可視/不可視選択
    auto menu = std::make_shared<QMenu>(nullptr);
    auto CheckingFunc = [=](bool, Qt::CheckState state){
        for(auto &item: items) {
            int chkcol = item->childCount() == 0 ? CellTreeWidget::TERM_CHECKBOX_COLUMN
                                                 : CellTreeWidget::PARENT_CHECKBOX_COLUMN;
            item->setCheckState(chkcol, state);
        }
        this->selectionModel()->clearSelection();
    };
    auto actCheck = std::make_unique<QAction>(tr("Check"));
    connect(actCheck.get(), &QAction::triggered, this, std::bind(CheckingFunc, std::placeholders::_1, Qt::Checked));
    menu->addAction(actCheck.get());
    auto actUncheck = std::make_unique<QAction>(tr("Uncheck"));
    connect(actUncheck.get(), &QAction::triggered, std::bind(CheckingFunc, std::placeholders::_1, Qt::Unchecked));
    menu->addAction(actUncheck.get());


    // ############### ここからOpacity調整部分
    menu->addSeparator();
    auto *sliderAction = new QWidgetAction(menu.get());
    auto *sliderLayout = new QVBoxLayout();
    auto slider = new OpacitySlider(Qt::Horizontal, menu.get());
    slider->setRange(0, 255);
    slider->setValue(0.5*slider->maximum());

//    // opacityの初期値に平均値をセットする...がこれはセルが多いと処理が重い
//    float opacity = 0;
//    int itemCount = 0;
//    for(const auto & item: selectedTerminalItems()) {
//        auto it = this->cellObjMap_->find(item->text(FULLNAME_COLUMN).toStdString());
//        if(it != cellObjMap_->cend()) {
//            ++itemCount;
//            opacity += it->second.opacity_;
//        }
//    }
//    opacity /= itemCount;
//    slider->setValue(opacity*slider->maximum());
    // 選択セルが1個の場合現在のopacityを適用する
    if(items.size() == 1 && items.front()->childCount() == 0) {
        auto it = this->cellObjMap_->find(items.front()->text(FULLNAME_COLUMN).toStdString());
        if(it != cellObjMap_->cend()) slider->setValue(it->second.opacity_*slider->maximum());
    }
    auto opacityUpdateFunc = [=](){
        std::vector<std::string> cellNames;
        // itemはQTreeWidgetItem*型
        std::unordered_set<QTreeWidgetItem*> terminalItems = GetTerminalItem(this->selectedItems());
        if(terminalItems.empty()) return;
        for(const auto &item: terminalItems) {
            cellNames.emplace_back(item->text(CellTreeWidget::FULLNAME_COLUMN).toStdString());
        }
        emit requestChangeOpacity(slider->value(), cellNames);
        menu->close();
    };
    connect(slider, &OpacitySlider::sliderReleased, this, opacityUpdateFunc);
    connect(slider, &OpacitySlider::cursorJumpEnded, this, opacityUpdateFunc);
    auto label = new QLabel(tr("Opacity:"), menu.get());
    label->setAlignment(Qt::AlignLeft);
    sliderLayout->addWidget(label);
    sliderLayout->addWidget(slider);
    auto *sliderWidget = new QWidget(menu.get());
    sliderWidget->setLayout(sliderLayout);
    sliderAction->setDefaultWidget(sliderWidget);
    menu->addAction(sliderAction);

    menu->exec(ev->globalPos());
}


std::unordered_set<QTreeWidgetItem *> CellTreeWidget::selectedTerminalItems()
{
    std::unordered_set<QTreeWidgetItem*> retItems;
    for(QTreeWidgetItem* item: this->selectedItems()) {
//        retItems.merge(GetTerminalItem(item));
        MergeHashSet(retItems, GetTerminalItem(item));
    }
    return retItems;
}

void CellTreeWidget::setChildState(Qt::CheckState state, QTreeWidgetItem *childItem)
{
    // partially状態は伝搬させない
    if(state == Qt::PartiallyChecked) return;

    // とりあえず子ノードにチェックする
    auto numChild = childItem->childCount();
    if(numChild == 0) {
        // childItemは末端ノード
        childItem->setCheckState(CellTreeWidget::TERM_CHECKBOX_COLUMN, state);
        emit checkedStateChanged(childItem->text(CellTreeWidget::FULLNAME_COLUMN).toStdString(), state == Qt::Checked);
    } else {
        childItem->setCheckState(CellTreeWidget::PARENT_CHECKBOX_COLUMN, state);
        for(int i = 0; i < numChild; ++i) {
            setChildState(state, childItem->child(i));
        }
    }
}

void CellTreeWidget::handleItemChanged(QTreeWidgetItem *item, int column)
{
    // 一時的にdisconnectしておかないとitemChangedの伝播で大変なことになる。
    // その代わりチェックを入れたり外したりした時は手動でsignalをemitする必要が有る。
    disconnect(this, &QTreeWidget::itemChanged, this, &CellTreeWidget::handleItemChanged);

    // 親ノードがあれば親ノードは子ノードを調べて状態決定する
    if(item->parent()) setParentState(item->parent());

    auto state = item->checkState(column);
    if(item->childCount() != 0) {
        // 子持ちノードの場合子ノードに状態を伝搬させていく
        for(int i = 0; i < item->childCount(); ++i) setChildState(state, item->child(i));
    } else {
        // 末端ノードの場合 チェック状態に応じてadded/removedシグナルをemitする。
        emit checkedStateChanged(item->text(CellTreeWidget::FULLNAME_COLUMN).toStdString() , state == Qt::Checked);
    }
    connect(this, &QTreeWidget::itemChanged, this, &CellTreeWidget::handleItemChanged);
}

