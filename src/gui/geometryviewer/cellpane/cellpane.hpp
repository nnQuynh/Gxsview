/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef CELLPANE_HPP
#define CELLPANE_HPP

#include <list>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>
#include <QFont>
#include <QList>
#include <QString>
#include <QTreeWidgetItem>
#include <QWidget>
#include "component/picojson/picojson.h"
#include "core/geometry/geometry.hpp"
#include "core/utils/progress_utils.hpp"
#include "gui/geometryviewer/cellpane/customcellpanetreewidget.hpp"


class Simulation;
struct GuiConfig;
struct CellObject;

namespace Ui {
class CellPane;
}

class CellPane : public QWidget
{
	Q_OBJECT
#ifdef ENABLE_TCP
//    friend class GeometryViewer;
//    friend class MainWindow;
    friend class CommandExecutor;
#endif

public:
    struct jkey {
      static constexpr char CELLPANE[] = "cellPane";
      static constexpr char DISPLAYEDCELLES[] = "displayedCells";
      static constexpr char NOTDISPLAYEDCELLES[] = "notDisplayedCells";
    };
    static constexpr int CHK_SPACING_SIZE = 3;

    // guiconfはguiconf.numthreadsしか使っていないのでintにしても良い。
    explicit CellPane(QWidget *parent, const std::unordered_map<std::string, CellObject>* cellObjMap);
	~CellPane();
    // チェックのついている末端セル名のsetを返す
	std::set<std::string> getCheckedCellNames() const;
    // チェックのついていない末端セル名のsetを返す
    std::set<std::string> getUncheckedCellNames() const;
    void clearSelection() {treeWidget_->clearSelection();}
    // テーブルのアップデート(別の入力ファイル読み込みなどでセル構造が変わった場合)
    void updateCellPane(const geom::Geometry::cellmap_type &cmap, const std::vector<std::string> &cellNameList, int numThreads);
    // あとからTopLevelItem追加する場合。主に二重定義セルの追加を想定している。
    void appendToplevelItems(const std::vector<std::shared_ptr<const geom::Cell>> &cells);

	void retranslate();
	void clear();
	// セルペインの（スクロールせずに表示できる）最低幅
	int minimumNoScrollWidth() const;

	// cellNameを与えて、それが現在checked状態かを返す
	bool isChecked(const std::string &cellName) const;
	// cellNameを与えて、チェック状態を第二引数のようにセットする。
	void setChecked(const std::string &cellName, bool state);

    // 不正セルのデータをクリアする。
    void clearInvalidCellData();


    // 状態保存・復元
    void restoreJson(const picojson::value &val);
    picojson::value json() const;


public slots:
    void setCheckedAll(bool value);
    void updateFont(const QFont &font);

signals:
    // CellPaneは可視化セルの増減を↓のメソッドで伝達している
    // GeometryViewerの変更セルなどの設定へconnectされている。
    void checkedStateChanged(const std::string& cellName, bool isCheked);
    void requestSelectCells(const std::vector<QString>&);
    // 第2引数のセルのalpha値を第一引数の値に変更するようにリクエストする。
   void requestChangeOpacity(int, const std::vector<std::string>&);


private:
	Ui::CellPane *ui;
    CellTreeWidget *treeWidget_;
	// treeを毎回たどるのはしんどいので末端アイテムはmapで管理する。
	// キー：末端アイテムのフルネーム,  値:itemへのポインタ
    using TerminalCellMapType = std::unordered_map<std::string, std::pair<QTreeWidgetItem*, std::shared_ptr<const geom::Cell>>>;
    TerminalCellMapType terminalCellMap_;
    // cellObjMap_はstringをキーにして,CellObject(actorやopacityなど)を格納している。
    // これはどっちかというとactorをキャッシュしておくmapなので非表示セルなどのデータは無いことに注意。
    const std::unordered_map<std::string, CellObject> *cellObjMap_;

private slots:
    void expandFileTree(bool doExpand);
    void hideExpandingWidgets(bool doHide);
	void setDefaultCheck();



};



#endif // CELLPANE_HPP
