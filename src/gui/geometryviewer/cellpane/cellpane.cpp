/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "cellpane.hpp"
#include "ui_cellpane.h"

#include <unordered_set>

#include <QHeaderView>
#include <QTreeWidget>

#include "core/simulation.hpp"
#include "core/geometry/geometry.hpp"
#include "core/geometry/cell/cell.hpp"
#include "core/geometry/cell/cellname_utils.hpp"
#include "core/utils/time_utils.hpp"
#include "core/utils/workerinterface.hpp"
#include "gui/config/guiconfig.hpp"
#include "gui/geometryviewer/cellobject.hpp"

namespace {



// セル名を再帰的に辿ってフルネームセル名をキーに、直属の親セル名のマップを作る。
// TODO 再帰するから遅いのであって、最初に"<"でスプリットしてツリーを作れば再帰は避けられる
//      結局並列化するまでやらなければ速度は上がらないけど。
void makeCellMap (const std::string name,
				  std::map<std::string, std::string, bool(*)(const std::string&, const std::string&)>* cmap)
{
	std::string::size_type pos = name.find_first_of("<");
	if(pos == std::string::npos) {
		// セル名に"<"を含まなければ親なしなので追加して終わり。
		cmap->emplace(name, "");
	} else {
		// "<"より後ろの部分が親セル名
		std::string parentCellName{name.substr(pos+1, name.size()-pos-1)};
		cmap->emplace(name, parentCellName);
		// 親セルがセルマップに未登録なら親セルも登録(そして登録時には親の親がチェックされる)
		if(cmap->find(parentCellName) == cmap->end()) {
			makeCellMap(parentCellName, cmap);
		}
	}
	return;
}

}  // end anonymous namesapce

// makeCellMapを並列実行するworker
class MakingCellMapWorker;
template <> struct WorkerTypeTraits<MakingCellMapWorker> {
	using result_type = std::map<std::string, std::string, bool(*)(const std::string&, const std::string&)>;
};
class MakingCellMapWorker: public WorkerInterface<MakingCellMapWorker>
{
public:
//	using result_type = std::map<std::string, std::string, bool(*)(const std::string&, const std::string&)>;
	typedef WorkerTypeTraits<MakingCellMapWorker>::result_type result_type;
	MakingCellMapWorker(const std::vector<std::string> *cellNames)
		: cellNames_(cellNames)
	{;}

	void operator() (std::atomic_size_t *counter, std::atomic_bool *stopFlag,
					 size_t threadNumber, size_t startIndex, size_t endIndex,
                     result_type *workerResult, std::exception_ptr *ep, bool quiet)
	{
		(void) threadNumber;
        (void) quiet;
		// result_typeでは比較関数を与えていないのでインスタンス生成時に比較関数を与えないとinsert時にバグる。
        result_type cmap(geom::cellNameLess);
		*workerResult = cmap;
		try{
			for(size_t i = startIndex; i < endIndex; ++i) {
				if(stopFlag->load()) return;
				makeCellMap(cellNames_->at(i), &cmap); // const mapの読みだしなのdata raceしないはず
				++(*counter);
			}
			workerResult->insert(std::make_move_iterator(cmap.begin()), std::make_move_iterator(cmap.end()));
		} catch (...) {
			*ep=std::current_exception();
		}
	}

	static result_type collect(std::vector<result_type> *resultVec)
	{
        result_type result(geom::cellNameLess);
		for(auto &cm: *resultVec) {
			result.insert(std::make_move_iterator(cm.begin()), std::make_move_iterator(cm.end()));
		}
        return result;
	}

	static OperationInfo info() {
		return OperationInfo(
                    QObject::tr("Progress cellpane initialization").toStdString(),
					QObject::tr("Initializing the cell child-parent connection").toStdString(),
					QObject::tr("Canceling cell tree construction").toStdString(),
					"");
	}

private:
	const std::vector<std::string> *cellNames_;
};




CellPane::CellPane(QWidget *parent, const std::unordered_map<std::string, CellObject> *cellObjMap) :
	QWidget(parent),
    ui(new Ui::CellPane), cellObjMap_(cellObjMap)
{
	ui->setupUi(this);
    qRegisterMetaType<std::vector<std::string>>("std::vector<std::string>");
    qRegisterMetaType<std::vector<QString>>("std::vector<QString>");

    treeWidget_ = new CellTreeWidget(this, cellObjMap_);
    treeWidget_->setHeaderLabels({tr("Cell"), tr("Visible")});
    QSizePolicy sizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    sizePolicy.setHorizontalStretch(0);
    sizePolicy.setVerticalStretch(0);
    sizePolicy.setHeightForWidth(treeWidget_->sizePolicy().hasHeightForWidth());
    treeWidget_->setSizePolicy(sizePolicy);
    treeWidget_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    ui->verticalLayout->addWidget(treeWidget_);
    // QTreeWidgetItemはemitしない。QTreeWidgetがitemChanged(*item, column)をemitする。
    // Treeのチェック状態が変化した場合に適当に判断して cellNameAdded(std::string)/cellNameRemoved(std::string)をemitする。
    connect(treeWidget_, SIGNAL(checkedStateChanged(std::string,bool)), this, SIGNAL(checkedStateChanged(std::string,bool)));

    connect(ui->pushButtonRestoreDefaultCheck, &QPushButton::pressed, this, &CellPane::setDefaultCheck);
    connect(ui->pushButtonCheckAll, &QPushButton::pressed, this, [this](){this->setCheckedAll(true);});
    connect(ui->pushButtonCheckNone, &QPushButton::pressed, this, [this](){this->setCheckedAll(false);});
    connect(ui->pushButtonExpand, &QPushButton::pressed, this, [this](){expandFileTree(true);});
    connect(ui->pushButtonCollapse, &QPushButton::pressed, this, [this](){expandFileTree(false);});
    hideExpandingWidgets(true);

    // 複数アイテム選択
    connect(treeWidget_, &CellTreeWidget::itemSelectionChanged, this, [=](){
//        auto items = treeWidget_->selectedItems();
        auto items = treeWidget_->selectedTerminalItems();

        if(items.empty()) return;
        std::vector<QString> selectedCellNames;
        for(const auto &item: items) {
            selectedCellNames.emplace_back(item->text(CellTreeWidget::FULLNAME_COLUMN));
        }
        emit requestSelectCells(selectedCellNames);
    });
    connect(treeWidget_, &CellTreeWidget::requestChangeOpacity, this, [=](int a, const std::vector<std::string> &list){
        emit requestChangeOpacity(a, list);
    });

}

CellPane::~CellPane() {delete ui;}

// セルペインでチェックのついている末端セルのリストを返す。
std::set<std::string> CellPane::getCheckedCellNames() const
{
	std::set<std::string> cellNames;
    for(const auto &cp: terminalCellMap_) {
        if(cp.second.first->checkState(CellTreeWidget::TERM_CHECKBOX_COLUMN) == Qt::Checked) cellNames.emplace(cp.first);
    }
    return cellNames;
}

std::set<std::string> CellPane::getUncheckedCellNames() const
{
    std::set<std::string> cellNames;
    for(const auto &cp: terminalCellMap_) {
        if(cp.second.first->checkState(CellTreeWidget::TERM_CHECKBOX_COLUMN) == Qt::Unchecked) cellNames.emplace(cp.first);
    }
    return cellNames;
}


// 階層構造の一番下の名前を返す。MCNP記法ではfirst name
QString deepestName(const QString &name)
{
	int pos = name.indexOf("<");
    return (pos < 0) ? name : name.mid(0, pos);
}



void CellPane::appendToplevelItems(const std::vector<std::shared_ptr<const geom::Cell> > &cells)
{
    for(const auto &cell: cells) {
        QTreeWidgetItem *item = new QTreeWidgetItem(treeWidget_);
        mDebug() << "appending cell name===" << cell->cellName();
        item->setText(CellTreeWidget::CELLNAME_COLUMN, QString::fromStdString(cell->cellName()));
        item->setText(CellTreeWidget::FULLNAME_COLUMN, QString::fromStdString(cell->cellName()));
        item->setCheckState(CellTreeWidget::TERM_CHECKBOX_COLUMN, Qt::Checked);
        terminalCellMap_.emplace(cell->cellName(), std::make_pair(item, cell));
        treeWidget_->addTopLevelItem(item);
    }
    for(int i = 0 ; i < treeWidget_->columnCount(); ++i) {
        treeWidget_->resizeColumnToContents(i);
    }
}

// cmapはセルの密度やインポータンスを調べるために必要とされている。
void CellPane::updateCellPane(const geom::Geometry::cellmap_type &cmap, const std::vector<std::string> &cellNameList, int numThreads)
{
	utils::SimpleTimer timer;
	this->clear();

	// 子ノードフルネームをキーとして、親ノードフルネームを格納するマップ
	// 順序付関数を定義し、上の階層がが先になるようにする。
    std::cout << "Creating the cell map ...." << std::flush;
    timer.start();
    std::map<std::string, std::string, bool(*)(const std::string&, const std::string&)> cellNameMap(geom::cellNameLess);
    // シンプルなシングルスレッドでのやり方
    for(auto &cellName: cellNameList) makeCellMap(cellName, &cellNameMap);
    (void) numThreads;  // とりあえず今はシングルスレッド版で実行しているのでunusedする

//	// マルチスレッド版。言うほど速度は変わらないがprogress出せるメリットはある。
//	auto mkCmapInfo = MakingCellMapWorker::info();
//	mkCmapInfo.numTargets = cellNameList.size();
//	mkCmapInfo.numThreads = numThreads;
//	cellMap = ProceedOperation<MakingCellMapWorker>(mkCmapInfo, &cellNameList);
    timer.stop();
    mDebug() <<  ".... done in" << timer.msec() << "(ms).";

//timer.stop();
////mDebug() << "初期化時間(ms)===" << timer.msec();
    std::cout << "Appending cell-tree items ...." << std::flush;
    timer.start();
	// cellMapは階層の上の方が先に来ているので上の階層からアイテムを構築する。
	// 一意なフルネーム--アイテム  生成したらここに追加
	std::unordered_map<QString, QTreeWidgetItem*> itemMap;
	QList<QTreeWidgetItem*> topItemList;
    for(auto &cellPair: cellNameMap) {
		QString child{QString::fromStdString(cellPair.first)};
		QString parent{QString::fromStdString(cellPair.second)};
//		mDebug() << "アイテムツリー作成開始 child===" << child << "parent=" << parent;
		QTreeWidgetItem *item;
		if(parent.isEmpty()) {
            item = new QTreeWidgetItem(treeWidget_);
			topItemList << item;
		} else {
			item = new QTreeWidgetItem(itemMap.at(parent));
		}

        item->setText(CellTreeWidget::CELLNAME_COLUMN, deepestName(child));
        item->setText(CellTreeWidget::FULLNAME_COLUMN, child);

		// ここの段階ではまだ末端アイテムかわからないからチェックは付けない
		// item->setCheckState(CHECK_COLUMN, Qt::Checked);
		itemMap.emplace(child, item);
	}
    treeWidget_->addTopLevelItems(topItemList);

timer.stop();
mDebug() << ".... done in " << timer.msec() << "(ms)";
std::cout << "Setting expand/collapse buttons ...." << std::flush;
timer.start();

    // cellに階層構造があればexpand/collapseボタンを表示する
    for(int i = 0; i < treeWidget_->topLevelItemCount(); ++i) {
        auto item = treeWidget_->topLevelItem(i);
        if(item->childCount() != 0) {
            this->hideExpandingWidgets(false);
            break;
        }
    }

timer.stop();
mDebug() << ".... Done in " << timer.msec() << "(ms)";
std::cout << "Creating the cell-tree ...." << std::flush;
timer.start();
	/*
	 *  できたツリーを再帰的にたどりながら状態等を設定する。
	 * この過程ではtoplevelItemから木構造をたどるので並列不可。
	 * 一応toplevelItemごとの並列はできるが、だいたいのmcnp入力では
	 * ごく少数ののtoplevelItemに大量のセルがくっついている構造なので
	 * 並列化してもあまり意味はない。
     *
     * TODO 従ってbarなしプログレスダイアログを出してうだうだするだけ。
	 *      セルの総数はわかっているのである程度はプログレスを出せる可能性はある。
	 *
	 *
	 * constructTree関数は
	 * ・itemをexpandする
	 * ・itemに子がある場合は1列目になければ2列めにチェックボックスを追加する。
	 * ・itemツリーの末端をcellMapへ登録する。
	*/
    std::function<void(QTreeWidgetItem*, TerminalCellMapType*)>
        constructTree = [&constructTree, &cmap](  // 再帰ラムダ関数なので自分自身を参照キャプチャする必要がある。
                               QTreeWidgetItem *item,
                               TerminalCellMapType *tcmap) {
		item->setExpanded(true);
		auto numChild = item->childCount();
		if(numChild == 0) {
            item->setCheckState(CellTreeWidget::TERM_CHECKBOX_COLUMN, Qt::Unchecked);
            auto cellName = item->text(CellTreeWidget::FULLNAME_COLUMN).toStdString();
            tcmap->emplace(cellName, std::make_pair(item, cmap.at(cellName)));
		} else {
            item->setCheckState(CellTreeWidget::PARENT_CHECKBOX_COLUMN, Qt::Unchecked);
			for(int i = 0; i < numChild; ++i) {
                constructTree(item->child(i), tcmap);
			}
		}
    };  // ここまでラムダ定義

	for(auto &topItem: topItemList) {
		constructTree(topItem, &terminalCellMap_);
	}

timer.stop();
mDebug() << " .... Done in " << timer.msec() << "(ms)";
std::cout << "Setting default folding state ...." << std::flush;
timer.start();



	// 末端itemに親がある場合は、親がトップレベルでなければ1レベルだけ畳む。
	for(auto &itemPair: terminalCellMap_) {
        auto parentItem = itemPair.second.first->parent();  // itemPair.secondはstd::pair<item*, cell_ptr>
		if(parentItem && topItemList.indexOf(parentItem) == -1) {
			parentItem->setExpanded(false);
		}
	}
timer.stop();
mDebug() << ".... Done in" << timer.msec() << "(ms)";
std::cout << "Applying the default check rule ...." << std::flush;
timer.start();



timer.stop();
mDebug() << ".... Done in" << timer.msec() << "(ms)";
std::cout << "Applying other settings ...." << std::flush;
timer.start();

    // treeWidget_->resizeColumnToContents(CELLNAME_COLUMN);
    // treeWidget_->resizeColumnToContents(SPACE_COLUMN);
    for(int i = 0 ; i < treeWidget_->columnCount(); ++i) {
        treeWidget_->resizeColumnToContents(i);
        treeWidget_->resizeColumnToContents(i);
    }

    // importanceが0以下、あるいはdensityが一定値以下のセルはデフォルトでは表示しない設定
    setDefaultCheck();

timer.stop();
mDebug() << ".... Done in" << timer.sec() << "(ms)";
timer.start();


}





void CellPane::retranslate()
{
    ui->retranslateUi(this);
    treeWidget_->setHeaderLabels({tr("Cell"), tr("Visible")});
}

void CellPane::clear()
{
    treeWidget_->clear();
	terminalCellMap_.clear();
    this->hideExpandingWidgets(true);
}

int CellPane::minimumNoScrollWidth() const
{
	int padding =15;
	int wid = ui->pushButtonCheckAll->width() + ui->pushButtonCheckAll->width() + ui->pushButtonCheckNone->width();
    //wid = std::max(wid, treeWidget_->minimumWidth());
//	int wid2 = treeWidget_->columnWidth(0) + QFontMetrics(treeWidget_->font()).width("0")*4;
    int wid2 = treeWidget_->columnWidth(0) + QFontMetrics(treeWidget_->font()).horizontalAdvance("0")*4;
    wid = std::max(wid, wid2);
	return (wid + 2*padding)*1.05;
}

bool CellPane::isChecked(const std::string &cellName) const
{
	// TreeWidget版.treeたどるの面倒くさいからマップを用意しておいて使う
    return terminalCellMap_.at(cellName).first->checkState(CellTreeWidget::TERM_CHECKBOX_COLUMN) == Qt::Checked;
}


void CellPane::setChecked(const std::string &cellName, bool state)
{
	Qt::CheckState qstate = state ? Qt::Checked : Qt::Unchecked;
    auto it = terminalCellMap_.find(cellName);
    if(it != terminalCellMap_.end()) {
        it->second.first->setCheckState(CellTreeWidget::TERM_CHECKBOX_COLUMN, qstate);
    } else {
        mWarning("Cell ", cellName, " not found. setCheced() ignored.");
    }
}

void CellPane::clearInvalidCellData()
{
    // 不適切セルのチェックを外す
    static const QString DDEF_PREFIX = QString::fromStdString(geom::doubleDefinedCellPrefix());
    static const QString UNDEFINED = QString::fromStdString(geom::undefindeCellPrefix());

    for(int i = 0; i < treeWidget_->topLevelItemCount(); ++i) {
        auto topLevelName = treeWidget_->topLevelItem(i)->text(CellTreeWidget::CELLNAME_COLUMN);
        if(geom::isInvalidRegionName(topLevelName.toStdString())) {
            treeWidget_->topLevelItem(i)->setCheckState(CellTreeWidget::TERM_CHECKBOX_COLUMN, Qt::Unchecked);
        }
    }

    // 不適切セルのエントリを削除
    for(int i = treeWidget_->topLevelItemCount()-1; i >= 0; --i) {
        auto topLevelName = treeWidget_->topLevelItem(i)->text(CellTreeWidget::CELLNAME_COLUMN).toStdString();
        if(geom::isInvalidRegionName(topLevelName)) {
            treeWidget_->takeTopLevelItem(i);
            // terminalCellMap_からも削除
            auto it = terminalCellMap_.find(topLevelName);
            if(it != terminalCellMap_.end()) terminalCellMap_.erase(it);
        }
    }
}


void CellPane::restoreJson(const picojson::value &val)
{
    namespace pj = picojson;
    this->setCheckedAll(false);
    std::unordered_set<std::string> savedCells;  // jsonに記録されているセルの名前リスト
    const pj::array jarray = val.get<pj::object>().at(jkey::DISPLAYEDCELLES).get<pj::array>();
    for(const auto &jval: jarray) {
        auto cellName = jval.get<std::string>();
        this->setChecked(cellName, true);
        savedCells.emplace(std::move(cellName));
    }

    // checkedでもuncheckedでも無いセルを探すためuncheckedセルもリストアップする
    const pj::array jarray2 = val.get<pj::object>().at(jkey::NOTDISPLAYEDCELLES).get<pj::array>();
    for(const auto &jval: jarray2) savedCells.emplace(jval.get<std::string>());

    std::unordered_set<std::string> unSavedCells;
    for(const auto &cellPair: this->terminalCellMap_) {
        if(savedCells.find(cellPair.first) == savedCells.end()) unSavedCells.emplace(cellPair.first);
    }

    //    mDebug() << "unsaved cell===" << unSavedCells;
    for(const auto &unsavedCellName: unSavedCells) {
        const std::shared_ptr<const geom::Cell> &cell = terminalCellMap_.at(unsavedCellName).second;
        if(cell->importance() > 0 && cell->isHeavierThanAir()) this->setChecked(cell->cellName(), true);
    }
}

picojson::value CellPane::json() const
{
    picojson::object obj;
    // checkのついているセルを追加
    auto checkedCells = getCheckedCellNames();
    auto notChecked = getUncheckedCellNames();
    obj.insert(std::make_pair(jkey::DISPLAYEDCELLES, picojson::array(checkedCells.cbegin(), checkedCells.cend())));
    obj.insert(std::make_pair(jkey::NOTDISPLAYEDCELLES, picojson::array(notChecked.cbegin(), notChecked.cend())));

    return picojson::value(obj);
}



void CellPane::setCheckedAll(bool value)
{
	Qt::CheckState state = value ? Qt::Checked : Qt::Unchecked;
	for(auto &cellpair: terminalCellMap_) {
        cellpair.second.first->setCheckState(CellTreeWidget::TERM_CHECKBOX_COLUMN, state);
    }
}


void CellPane::updateFont(const QFont &font)
{
    std::vector<QWidget*> allWidgets_ = std::vector<QWidget*>{
            this, treeWidget_, ui->pushButtonCheckAll, ui->pushButtonCheckNone, ui->pushButtonCollapse,
            ui->pushButtonExpand, ui->pushButtonRestoreDefaultCheck,
            treeWidget_->header()
    };
    for(auto &wid: allWidgets_) wid->setFont(font);
}

void CellPane::expandFileTree(bool doExpand)
{
    if(doExpand) {
        treeWidget_->expandAll();
    } else {
        treeWidget_->collapseAll();
    }
}

void CellPane::hideExpandingWidgets(bool doHide)
{
    ui->pushButtonExpand->setHidden(doHide);
    ui->pushButtonCollapse->setHidden(doHide);
}

void CellPane::setDefaultCheck()
{
    QTreeWidgetItem *item;
    for(const auto &itemPair: terminalCellMap_) {  // terminalCellMapはアイテムツリーの末端を集めてたマップ
        // importanceが0以下、あるいはdensityが一定値以下のセルはデフォルトでは表示しない設定
        item = itemPair.second.first;
        const std::shared_ptr<const geom::Cell> &cell= itemPair.second.second;
        Qt::CheckState state = cell->importance() > 0 && cell->isHeavierThanAir() ? Qt::Checked : Qt::Unchecked;
        item->setCheckState(CellTreeWidget::TERM_CHECKBOX_COLUMN, state);
    }
}


