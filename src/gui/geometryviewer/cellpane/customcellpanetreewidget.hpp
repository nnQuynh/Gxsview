/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef CUSTOMCELLPANETREEWIDGET_HPP
#define CUSTOMCELLPANETREEWIDGET_HPP

#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <QFont>
#include <QList>
#include <QTreeWidget>
#include <QTreeWidgetItem>
Q_DECLARE_METATYPE(QList<QTreeWidgetItem*>)
Q_DECLARE_METATYPE(std::vector<std::string>)

class QEvent;
class QMouseEvent;
struct CellObject;

// 独自の右クリックメニューを実装するためにQTreeWidgetを継承して作成されたクラス。
class CellTreeWidget : public QTreeWidget
{
    Q_OBJECT
public:
    static constexpr int CELLNAME_COLUMN = 0;
    static constexpr int PARENT_CHECKBOX_COLUMN = 0;  // 末端ではないitemは０列にチェックボックスを設ける
    static constexpr int TERM_CHECKBOX_COLUMN = 1; // 末端itemのチェックボックス列。2行目にチェックボックスを付けたい
    static constexpr int FULLNAME_COLUMN = 3; // 一意な識別名を余分の列にキャッシュしておく
    CellTreeWidget(QWidget *parent, const std::unordered_map<std::string, CellObject> *cellObjMap);
    virtual ~CellTreeWidget(){}


    void mousePressEvent(QMouseEvent *ev) override final;
    void updateFont(const QFont &font);
    // 選択されたアイテムの末端アイテムを返す
    std::unordered_set<QTreeWidgetItem*> selectedTerminalItems();

signals:
    // 可視セルとして追加/削除されたセル名とチェック状態をemitする。
    void checkedStateChanged(const std::string& cellName, bool isCheked);
    void requestChangeOpacity(int, const std::vector<std::string>&);

private:
    const std::unordered_map<std::string, CellObject> *cellObjMap_;

private slots:
    void setChildState(Qt::CheckState state, QTreeWidgetItem *childItem);
    void handleItemChanged(QTreeWidgetItem *item, int column);
};



#endif // CUSTOMCELLPANETREEWIDGET_HPP
