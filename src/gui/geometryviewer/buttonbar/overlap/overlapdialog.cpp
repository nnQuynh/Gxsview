/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "overlapdialog.hpp"
#include "ui_overlapdialog.h"

#include <thread>

#include <QApplication>
#include <QColor>
#include <QFont>
#include <QFontMetrics>
#include <QIcon>
#include <QSize>

#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>

#include "core/geometry/cell/cell.hpp"
#include "core/geometry/cell/cellname_utils.hpp"
#include "core/geometry/surface/surfacemap.hpp"
#include "core/material/material.hpp"
#include "core/reserved.hpp"


#include "gui/subdialog/messagebox.hpp"
#include "gui/geometryviewer/cellobject.hpp"
#include "gui/geometryviewer/geometryviewersettings.hpp"
#include "gui/config/guiconfig.hpp"


#include "gui/geometryviewer/invalidpointswriter.hpp"
#include "gui/subdialog/messagebox.hpp"
#include "gui/geometryviewer/buttonbar/overlap/ddefconstructor.hpp"
#include "gui/geometryviewer/buttonbar/overlap/gridoverlapdetector.hpp"
#include "gui/geometryviewer/buttonbar/overlap/overlapdialog.hpp"
#include "gui/geometryviewer/buttonbar/overlap/randomoverlapdetector.hpp"
#include "gui/geometryviewer/buttonbar/overlap/randomdetectorcontroller.hpp"
#include "gui/geometryviewer/polyconstructor.hpp"
#include "gui/geometryviewer/buttonbar/buttonbar.hpp"
#include "gui/settings.hpp"

namespace {
//constexpr char DDEF_AND_STRING[] = "_&_";

//// セル名２つからそれらが重複した領域の名前を作成する。
//std::string createDoubleDefinedName(const std::string &name1, const std::string &name2)
//{
//    if(geom::Cell::cellNameLess(name1, name2)) {
//        return geom::Cell::doubleDefinedCellPrefix() + name1 + DDEF_AND_STRING + name2;
//    } else {
//        return geom::Cell::doubleDefinedCellPrefix() + name2 + DDEF_AND_STRING + name1;
//    }
//}


// 重複領域の名前からもとのセル名２個の名前を返す。
//std::pair<std::string, std::string> ddefOriginalNames(const std::string &ddefName)
//{
//    std::string::size_type prefixPos = ddefName.find(geom::Cell::doubleDefinedCellPrefix());
//    assert(prefixPos != std::string::npos);
//    QStringList list = QString::fromStdString(ddefName.substr(geom::Cell::doubleDefinedCellPrefix().size())).split(QString(DDEF_AND_STRING));
//    assert(list.size() == 2);
//    return std::make_pair(list.at(0).toStdString(), list.at(1).toStdString());
//}
// (_Ddef_で始まる)二重定義領域の名前ならtrueを返す。
//bool isDoubleDefinedName(const std::string &invalidCellName)
//{
//    return QString::fromStdString(invalidCellName).startsWith(QString::fromStdString(geom::Cell::doubleDefinedCellPrefix()));
//}

// Undefined領域のCellObjectを作成
CellObject createUndefCellObj(
        const std::unordered_map<std::string, CellObject> *cellObjMap,
        const std::shared_ptr<geom::SurfaceMap> &sMap,
        const std::array<double, 6> &range,
        int timeOut
        )
{
    lg::LogicalExpression<int> undefPoly;
    geom::BoundingBox undefBB3 = geom::BoundingBox::emptyBox();
    // 未定義領域のBBの求め方は3通り
    // １．論理式から直接求める　（複雑体型ではまともに求まらない）
    // ２．引数のrangeから
    // ３．すでに求めている(非無限セル)通常セルのBBのOR連結
    for(const auto& cellPair: *cellObjMap) {

        const std::shared_ptr<const geom::Cell> &cell = cellPair.second.cell_;
        // セルのNOT連結時には未定義/二重定義領域は含めないこと。
        if(geom::isInvalidRegionName(cell->cellName())) continue;
        undefPoly *= cell->polynomial().complimented();
        /*
         *  結局undef領域のBoundingBoxはまともに求めるのは無理
         * 1.論理式が長いので今のdeteiledBB()はまともに答えを出せない
         * 2.個別のセルのcomplimentセルのBBをANDで結合させようにも、
         *   たとえば中空構造のセルのcomplimentのBBはuniversalになる。ので求まらない
         * ゆえに大体のケースでは失敗する割に、計算コストは多いのでdetailedBBは採用しない。
         */
        if(cellPair.second.bb_.isUniversal(false)) undefBB3 = geom::BoundingBox::OR(undefBB3, cellPair.second.bb_);
    }
    auto cell = std::make_shared<const geom::Cell>(
                geom::undefindeCellPrefix(),
                sMap,
                undefPoly,
                mat::Material::undef_material_ptr() , 0, -1);
    auto undefBB1 = cell->getBoundingBoxRoughFirst(timeOut);
    undefBB1 = geom::BoundingBox::AND(undefBB1, cell->getBoundingBoxDetailedFirst(0.1*timeOut));
    auto bb = geom::BoundingBox::AND(undefBB3, undefBB1);
//    auto undefBB2 = geom::BoundingBox(range);
//    if(!undefBB2.empty()) bb = geom::BoundingBox::AND(bb, undefBB2);
//    mDebug() << "bb1===" << undefBB1.info();
//    mDebug() << "bb3===" << undefBB3.info();
//    mDebug() << "bb2===" << undefBB2.info();
    mDebug() << "undef bb====" << bb.info();
    if(bb.empty()) {
        // 論理式とジオメトリのBBからundef領域のBBが求まらない場合
        // (例えばouter voidのような無限領域が未定義の場合)
        // 何らかのBBを適用する必要がある.
        bb = geom::BoundingBox(range);
    }
    return CellObject(cell, bb, cell->createImplicitFunction(), nullptr, 0, 0);
}
}  // end anonymous namespace


Overlap::DialogConfig OverlapDialog::config;

OverlapDialog::OverlapDialog(QWidget *parent, const std::array<double, 6> &initialRange) :
    QDialog(parent),
    ui(new Ui::OverlapDialog)
{
    ui->setupUi(this);

//    ui->groupBoxRecordSize->setHidden(true);  // 未実装機能は隠す
    this->setWindowTitle(tr("Checking invalid cells"));
    ui->groupBoxRange->setDisabled(ui->radioButtonUseBruteForce->isChecked());
    ui->labelMaxRecorPoints->setDisabled(ui->radioButtonUseBruteForce->isChecked());
    ui->spinBoxNumberToRecord->setDisabled(ui->radioButtonUseBruteForce->isChecked());
    ui->spinBoxNumberOfSamples->setEnabled(ui->radioButtonUseGridPoints->isChecked());
    rangeLineEdits_ = std::array<QLineEdit*, 6>{
        ui->lineEditXmin, ui->lineEditXmax,
        ui->lineEditYmin, ui->lineEditYmax,
        ui->lineEditZmin, ui->lineEditZmax,
    };
    connect(ui->pushButtonExecCheck, &QPushButton::pressed, this, &OverlapDialog::requestExecOverlapCheck);

    // 前回データの復元
    if(OverlapDialog::config.volume_ == Overlap::VOLUME::CURRENT_DISPLAYED) {
        ui->radioButtonDisplayedVolume->setChecked(true);
    } else if (OverlapDialog::config.volume_ == Overlap::VOLUME::WHOLE_SPACE) {
        ui->radioButtonWholeVolume->setChecked(true);
    } else {
        ui->radioButtonUserDefinedVolume->setChecked(true);
    }
    // rangeは前回セットしていればそちらを優先する
    if(OverlapDialog::config.range_) {
        this->setGridData(*OverlapDialog::config.range_.get());
    } else {
        this->setGridData(initialRange);
    }
    // methods
    if(OverlapDialog::config.method_ == Overlap::METHOD::GRID) {
        ui->radioButtonUseGridPoints->setChecked(true);
    } else if(OverlapDialog::config.method_ == Overlap::METHOD::RANDOM) {
        ui->radioButtonUseRandomPoints->setChecked(true);
    } else {
        ui->radioButtonUseBruteForce->setChecked(true);
    }
    ui->spinBoxNumberOfSamples->setValue(OverlapDialog::config.numPoints_);
    this->loadFont();
}


OverlapDialog::~OverlapDialog() {delete ui;}

Overlap::VOLUME OverlapDialog::getVolumeType() const
{
    if(ui->radioButtonDisplayedVolume->isChecked()) {
        return Overlap::VOLUME::CURRENT_DISPLAYED;
    } else if (ui->radioButtonWholeVolume->isChecked()) {
        return Overlap::VOLUME::WHOLE_SPACE;
    } else {
        return Overlap::VOLUME::USER_DEFINED;
    }
}

Overlap::METHOD OverlapDialog::getMethodType() const
{
    if(ui->radioButtonUseGridPoints->isChecked()) {
        return Overlap::METHOD::GRID;
    } else if(ui->radioButtonUseRandomPoints->isChecked()) {
        return Overlap::METHOD::RANDOM;
    } else {
        return Overlap::METHOD::BRUTE_FORCE;
    }
}

int OverlapDialog::numberOfSamples() const
{
    return ui->spinBoxNumberOfSamples->value();
}

int OverlapDialog::maxRecordingPoints() const
{
    return ui->spinBoxNumberToRecord->value();
}

void OverlapDialog::setNumberOfSamples(int value)
{
    ui->spinBoxNumberOfSamples->setValue(value);
}

bool OverlapDialog::bruteForceEnabled() const
{
    return ui->radioButtonUseBruteForce->isChecked();
}

int OverlapDialog::exec()
{
    int result = QDialog::exec();
    // static変数に状態を保存する。
    OverlapDialog::config.volume_ = this->getVolumeType();
    OverlapDialog::config.range_ = std::make_unique<std::array<double,6>>(getGridData());
    OverlapDialog::config.method_ = this->getMethodType();
    OverlapDialog::config.numPoints_ = ui->spinBoxNumberOfSamples->value();
    return result;
}

void OverlapDialog::setGridData(const std::array<double, 6> &range)
{
    assert(range.size() == rangeLineEdits_.size());
    for(size_t i = 0; i < range.size(); ++i) {
        rangeLineEdits_.at(i)->setText(QString::number(range.at(i)));
    }
}

std::array<double, 6> OverlapDialog::getGridData() const
{
    return std::array<double, 6> {
        ui->lineEditXmin->text().toDouble(), ui->lineEditXmax->text().toDouble(),
        ui->lineEditYmin->text().toDouble(), ui->lineEditYmax->text().toDouble(),
        ui->lineEditZmin->text().toDouble(), ui->lineEditZmax->text().toDouble(),
    };
}

void OverlapDialog::checkAndAccept()
{
    if(!ui->radioButtonUserDefinedVolume->isChecked()) {
        QDialog::accept();
        return;
    }
    static std::array<QString, 3>dirs{"x", "y", "z"};
    static std::array<QString, 2> UpOrLow{tr("upper limit"), tr("lower limit")};

    bool ok;
    for(size_t i = 0; i < rangeLineEdits_.size(); ++i) {
        rangeLineEdits_.at(i)->text().toDouble(&ok);
        if(!ok) {
            QString message = dirs[i/2] + " " + UpOrLow[i%2] + tr(" is invalid.")
                    + " string = " + rangeLineEdits_.at(i)->text();
            GMessageBox::warning(this, message, true);
            return;
        }
    }
    QDialog::accept();
    return;
}

void OverlapDialog::loadFont()
{
    const QFont &uiFont = settings::loadUiFont();
    const QFont &edFont = settings::loadEditorFont();
    std::vector<QWidget*> uiWidgets {
        ui->groupBoxMethods, ui->groupBoxRange, ui->groupBoxRecordSize
    };
    std::vector<QWidget*> edWidgets {
        ui->spinBoxNumberOfSamples, ui->spinBoxNumberToRecord,
        ui->lineEditXmax, ui->lineEditXmin, ui->lineEditYmax,
        ui->lineEditYmin, ui->lineEditZmax, ui->lineEditZmin
    };
    for(auto &wid: uiWidgets) wid->setFont(uiFont);
    for(auto &wid: edWidgets) wid->setFont(edFont);
}




// Staticメソッドの実装
// cellObjMapとcellsの違いは実質BoundingBoxを計算済みかどうか。
// 一本化するならcellObjMapの方１つになるが、cellsを引数に取るルーチンの方が多い(こっちは非GUIでも使うコアクラスだから)
OverlapDialog::Result OverlapDialog::checkOverlapCells(const std::array<double, 6> &currentDisplayedRange,
                                                       const std::unordered_map<std::string, CellObject> *cellObjMap,
                                                       const std::unordered_map<std::string, std::shared_ptr<const geom::Cell>> &cells,
                                                       const gconf::GuiConfig* gconf,
                                                       const std::shared_ptr<geom::SurfaceMap> &smap,
                                                       const GeometryViewerSettings &geomSettings,
                                                       QWidget *parent)
{
    constexpr int XSAMPLES = 10, YSAMPLES = 10, ZSAMPLES = 10;
    OverlapDialog od(parent, currentDisplayedRange);

    od.setNumberOfSamples(XSAMPLES*YSAMPLES*ZSAMPLES);
    auto result = od.exec();
    if(result == QDialog::Rejected) return  OverlapDialog::Result(false);

    assert(od.maxRecordingPoints() >= 0);

    // 検査領域を決定して、rangeに代入する。
    Overlap::VOLUME volumeType = od.getVolumeType();
    Overlap::METHOD methodType = od.getMethodType();

    std::array<double, 6> range;
    if(volumeType == Overlap::VOLUME::USER_DEFINED) {
        range = od.getGridData();
    }else if(volumeType == Overlap::VOLUME::WHOLE_SPACE) {
        // 全体領域を求める。とりあえず全セルのBB(universalBox除く)をORでつなげたもので良い
        geom::BoundingBox bb = geom::BoundingBox::emptyBox();
        for(const auto & cellPair: *cellObjMap) {
            geom::BoundingBox tmpBB = cellPair.second.bb_;
            if(!tmpBB.isUniversal(false)) bb = geom::BoundingBox::OR(tmpBB, bb);
        }
        range = bb.range();
    } else {
        range = currentDisplayedRange;
    }


    InvalidCellsData invalidCellsData;
    std::vector<std::shared_ptr<CellObject>> ddefCellObjs;
    std::shared_ptr<CellObject> undefCellObj;

    if(methodType == Overlap::METHOD::RANDOM) {
        // 乱数でランダムに空間をサーチする
        RandomDetectorController rdd(cells, range, gconf->cuiConfig.numThread, od.maxRecordingPoints(), parent);
        if(rdd.exec() == QDialog::Rejected) return OverlapDialog::Result(false);
        invalidCellsData = rdd.getInvalidCellsData();

    } else if (methodType == Overlap::METHOD::GRID) {
        // 格子上の点でチェックする。
        int numDirSample = std::cbrt(od.numberOfSamples());
        auto samples = std::array<int, 3>{numDirSample, numDirSample, numDirSample};
        OperationInfo operationInfo = GridOverlapDetector::info();
        operationInfo.numTargets = samples.at(0)*samples.at(1)*samples.at(2);
        operationInfo.numThreads = (gconf->cuiConfig.numThread <=0) ? 1 : static_cast<size_t>(gconf->cuiConfig.numThread);
        operationInfo.quiet = gconf->cuiConfig.quiet;
        invalidCellsData = ProceedOperation<GridOverlapDetector>(operationInfo,
                                                                 cells,
                                                                 range,
                                                                 samples,
                                                                 static_cast<size_t>(od.maxRecordingPoints()/operationInfo.numThreads));

    } else {
        // 総当り(brute force)でサーチする
        // 全組み合わせでセルのANDを取って、BBが非emptyなセルに関してはポリゴンを生成させる。
        // １個でもポリゴンが生成されたならばそれは二重定義領域。


        // 検証するセルのペアを作る。
        std::vector<std::pair<const std::shared_ptr<const geom::Cell>&, const std::shared_ptr<const geom::Cell>&>> cellPairs;
        for(auto it1 = cells.cbegin(); it1 != cells.cend(); ++it1){
            auto it2 = it1;
            while(++it2 != cells.cend()) cellPairs.emplace_back(it1->second, it2->second);
        }

        OperationInfo opDdefInfo = DdefConstructor::info();
        opDdefInfo.numTargets = cellPairs.size();
        opDdefInfo.numThreads = (gconf->cuiConfig.numThread <=0) ? 1 : static_cast<size_t>(gconf->cuiConfig.numThread);
        opDdefInfo.quiet = gconf->cuiConfig.quiet;
        std::unordered_map<std::string, CellObject>
            tmpCellObjMap = ProceedOperation<DdefConstructor>(opDdefInfo,
                                                              gconf->cuiConfig.numThread,
                                                              gconf,
                                                              cellPairs,
                                                              smap);

//        // ここをマルチスレッド化。cellPairsを受け取ってtmpCellIbjMapを返す
//        std::unordered_map<std::string, CellObject> tmpCellObjMap;
//        for(size_t i = 0; i < cellPairs.size(); ++i) {
//                auto polynomial = cellPairs.at(i).first->polynomial() * cellPairs.at(i).second->polynomial();
//                auto andCell = std::make_shared<const geom::Cell>(
//                            geom::Cell::createDoubleDefinedName(cellPairs.at(i).first->cellName(), cellPairs.at(i).second->cellName()),
//                            smap,
//                            polynomial,
//                            mat::Material::ddef_material_ptr(), 0, -1
//                            );
//                auto bb = andCell->boundingBox(gconf->cuiConfig.timeoutBB);
//                // BBが空なら交差なしは明白なので、この時点でリジェクトしてtargetには加えない
//                if(!bb.empty()) {
//                    tmpCellObjMap.emplace(andCell->cellName(), CellObject(andCell, bb, andCell->createImplicitFunction(), nullptr,0, 0));
//                }
//        }




        std::vector<std::string> targetRegionNames;
        targetRegionNames.reserve(tmpCellObjMap.size() + 1);
        for(const auto &objPair: tmpCellObjMap) targetRegionNames.emplace_back(objPair.second.cell()->cellName());


        // 未定義領域も同様にデータを作成
        CellObject undefObjForBruteForce = createUndefCellObj(
                    cellObjMap,
                    smap,
                    currentDisplayedRange, // ← BBがまともにも止まらない場合、この範囲を使う
                    gconf->cuiConfig.timeoutBB
                    );
        targetRegionNames.emplace_back(undefObjForBruteForce.cell()->cellName());
        tmpCellObjMap.emplace(undefObjForBruteForce.cell()->cellName(), undefObjForBruteForce);


        // ここからポリゴン作成開始
        OperationInfo operationInfo = PolyConstructor::defaultInfo();
        operationInfo.numTargets = targetRegionNames.size();
        operationInfo.waitingOperationText = tr("Checking cell overlap regions").toStdString();
        operationInfo.numThreads = static_cast<size_t>(gconf->cuiConfig.numThread);
        operationInfo.quiet = gconf->cuiConfig.quiet;
        std::atomic_long reservedMem(0);
        std::vector< std::tuple<std::string, vtkSmartPointer<vtkPolyData>, int, int, long> >
                polyDataTuples = ProceedOperation<PolyConstructor>(operationInfo,
                                                                   gconf->cuiConfig.numThread,
                                                                   targetRegionNames,
                                                                   tmpCellObjMap, geomSettings, nullptr,
                                                                   &reservedMem);
        // ポリゴンが生成されていれば不正なセルと判定する
        // タプルは先頭から、セル名、vtkSmartPointer<vtkPolyData>, 名目サンプル数、実サンプル数
        for(const auto &tp: polyDataTuples) {
            vtkSmartPointer<vtkPolyData> poly = std::get<1>(tp);
            if(poly->GetNumberOfPolys() != 0) {
                std::string invalidCellName = std::get<0>(tp);
                int nominalNPts = std::get<2>(tp);
                int actualNpts = std::get<3>(tp);
                auto actor = vtkSmartPointer<vtkActor>::New();
                const CellObject &oldObj = tmpCellObjMap.at(invalidCellName);
                auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
                mapper->SetInputData(poly);
                actor->SetMapper(mapper);

                if(geom::isDoubleDefinedName(invalidCellName)) {
                    invalidCellsData.ddefCellPairs.emplace(geom::ddefOriginalNames(invalidCellName));
                    // ddefCellObjs.emplace_back(std::make_shared<CellObject>(tmpCellObjMap.at(invalidCellName)));
                    // この実装↑ではpolydataは捨てているのでもったいない。
                    // 本当はここでActorまで作れるだけの情報はある, サンプル数も作りなおすべし
                    static const QColor ddefC(res::DOUBLE_COLSTR);
                    actor->GetProperty()->SetColor(ddefC.redF(), ddefC.greenF(), ddefC.blueF());
                    actor->GetProperty()->SetOpacity(static_cast<double>(ddefC.alpha())/255.0);
                    ddefCellObjs.emplace_back(std::make_shared<CellObject>(oldObj.cell_, oldObj.bb_, oldObj.implicitFunction_, actor, nominalNPts, actualNpts));
                } else {
                    invalidCellsData.hasUndefFound = true;
                    // undefCellObj = std::make_shared<CellObject>(oldObj);
                    static const QColor udefC(res::DOUBLE_COLSTR);
                    actor->GetProperty()->SetColor(udefC.redF(), udefC.greenF(), udefC.blueF());
                    actor->GetProperty()->SetOpacity(static_cast<double>(udefC.alpha())/255.0);
                    undefCellObj = std::make_shared<CellObject>(oldObj.cell_, oldObj.bb_, oldObj.implicitFunction_, actor, nominalNPts, actualNpts);
                }
            }
        }

    }  // 検出終わり


    // 何も発見しなければそれで終わり
    if(invalidCellsData.ddefCellPairs.empty() && !invalidCellsData.hasUndefFound) {
        GMessageBox::info(parent, "No undefined cells or duplicate cells found.", false);
        return OverlapDialog::Result(true);
    }
    // セル定義エラー点が記録されていればファイルに書き込む。
//    mDebug() << "Errro points ddef, undef=========" << invalidCellsData.ddefPointoAndCells.size() << invalidCellsData.undefPoints.size();
    std::thread fileWritingThread(InvalidPointsWriter(), invalidCellsData.ddefPointoAndCells, invalidCellsData.undefPoints);


    std::stringstream ss;
    ss << tr("Invalid cell(s) was detected.\n").toStdString();
    if(!invalidCellsData.ddefCellPairs.empty()) {
        ss << "\n\u00B7 " << tr("Overlapping cell pairs:").toStdString() << std::endl;
        for(const auto &p: invalidCellsData.ddefCellPairs) ss << "   " << p << std::endl;
    }
    if(invalidCellsData.hasUndefFound) ss << "\n\u00B7 " << tr("Undefined region");


    // ここから二重／未定義セルの作成。総当り法の場合,BBとplydataは構築済みなので再構築は避ける
    // GUI部品はメインスレッドでないと正しく動かないので、未定義セルや二重定義セルの
    // 陰関数生成のみをサブスレッドで実行する。


    std::unique_ptr<std::thread> cellCreationTh;
    if(!invalidCellsData.ddefCellPairs.empty() && ddefCellObjs.empty()) {
        cellCreationTh = std::make_unique<std::thread>([=, &ddefCellObjs](){
            geom::BoundingBox regionBB(range);
            // ここから干渉セルを作成する。
            for(const auto& cellPair: invalidCellsData.ddefCellPairs) {
                const std::shared_ptr<const geom::Cell> &cell1 = cells.at(cellPair.first);
                const std::shared_ptr<const geom::Cell> &cell2 = cells.at(cellPair.second);
                std::string newName = geom::createDoubleDefinedName(cell1->cellName(), cell2->cellName());
                auto equation = cell1->polynomial() * cell2->polynomial();
                std::shared_ptr<const geom::Cell>
                        cell = std::make_shared<const geom::Cell>(
                            newName,
                            smap,
                            equation,
                            mat::Material::ddef_material_ptr(), 0, -1
                            );

                // GeometryViewer::cellObjs_にappendしないとセルペインから描画対象として選択されてもpolygon構築できない。(out_of_rangeになる)
                auto bb = geom::BoundingBox::AND(cell->boundingBox(gconf->cuiConfig.timeoutBB), regionBB);
                vtkSmartPointer<vtkImplicitFunction> ifunc = cell->createImplicitFunction();
                ddefCellObjs.emplace_back(std::make_shared<CellObject>(cell, bb, ifunc, nullptr, 0, 0));
            }
        }); // cell creationスレッド終わり。
    }

    // 未定義セルのオブジェクトの作成
    if(invalidCellsData.hasUndefFound) {
        if(!undefCellObj) {
            undefCellObj
                    = std::make_shared<CellObject>(createUndefCellObj(
                                                       cellObjMap,
                                                       smap,
                                                       currentDisplayedRange,
                                                       gconf->cuiConfig.timeoutBB
                                                       ));
        }

        //ここからundef領域の高解像度化
        // FIXME この扱いは良いかどうかpending.なぜならポリゴンは凸とは限らないので内側の小さい領域のみを未定義領域サイズと誤認識することがある。
        // この改善には初期BBは可視化領域全体を対象として描画を実行する必要があるかもしれない。

        // undefObjのBBはまともに計算できることは稀なのでどうしても可視化領域全体がBBになる。
        // 故に一旦大きいBBで描画してから、ポリゴンの存在範囲でBBを求め、
        // それを2倍ほどしたBBで再度高品質描画を行う。
        // ちなみにこの時点ではまだ一度もポリゴンを構築していないのでundefObj.actor()はnullは使えず、
        // 一旦手動でポリゴン作成する必要がある。
        OperationInfo opInfo = PolyConstructor::defaultInfo();
        opInfo.numTargets = 1;
        opInfo.waitingOperationText = tr("Checking the undefined region bounds").toStdString();
        opInfo.numThreads = static_cast<size_t>(1);
        opInfo.sleepMsec = 50;
        opInfo.quiet = gconf->cuiConfig.quiet;
        std::atomic_long undefReservedMem(0);
        std::vector< std::tuple<std::string, vtkSmartPointer<vtkPolyData>, int, int, long> >
                undefPolyDataTuples = ProceedOperation<PolyConstructor>(
                    opInfo,
                    gconf->cuiConfig.numThread,
                    std::vector<std::string>{undefCellObj->cell()->cellName()},
                    std::unordered_map<std::string, CellObject> {std::make_pair(undefCellObj->cell()->cellName(), *undefCellObj.get())},
                    geomSettings, nullptr, &undefReservedMem
                    );

        vtkSmartPointer<vtkPolyData> poly = std::get<1>(undefPolyDataTuples.front());
        poly->ComputeBounds();
        std::array<double, 6> bounds;
        poly->GetBounds(bounds.data());
        geom::BoundingBox undefBb(bounds);
        if (undefBb.empty()) {
            QString message = tr("Undefined region detected, but volume estimation failed"
                                 " because it is very small.\nIt may not be drawn.");
            GMessageBox::warning(parent, message, false);
        } else {
            undefBb.expand(10);
            undefCellObj->setBB(undefBb);
        }

        // 後で再描画されるようにサンプリング数を０に設定しておく
        undefCellObj->numRealPoints_ = 0;
        undefCellObj->numRefPoints_ = 0;
    }

    if(invalidCellsData.hasUndefFound || !invalidCellsData.ddefCellPairs.empty()) {
        GMessageBox::warning(parent, QString::fromStdString(ss.str()), false);
    }
    fileWritingThread.join();
    if(cellCreationTh) cellCreationTh->join();

    // 検出領域あるいは表示領域の対角線長さ。検出点を描画するときに点の大きさ決めに使う。
    const std::array<double,6> rg = currentDisplayedRange;
    double regionSize = std::sqrt((rg[1]-rg[0])*(rg[1]-rg[0])
                                + (rg[3]-rg[2])*(rg[3]-rg[2])
                                + (rg[5]-rg[4])*(rg[5]-rg[4]));
    return Result(true, undefCellObj, ddefCellObjs, invalidCellsData, regionSize);
}

