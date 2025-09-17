/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "commandexecutor.hpp"

#include <QDir>

#include <vtkWindowToImageFilter.h>  // for exportGeomPNG

#ifdef SHADOW_BUILD
// シャドウビルド時には全ファイルが同じフォルダに集められる
    #include "ui_mainwindow.h"
    #include "ui_geometryviewer.h"
    #include "ui_settingpane.h"
    #include "ui_cellpane.h"
    #ifndef DISABLE_TAB_2DVIEW
        #include "ui_sectionalviewer.h"
    #endif
#else
//  非シャドウビルドではui_*.hはビルドルートに集められる
    #include "gui/ui_mainwindow.h"
    #include "gui/ui_geometryviewer.h"
    #include "gui/ui_settingpane.h"
    #include "gui/ui_cellpane.h"
    #ifndef DISABLE_TAB_2DVIEW
        #include "gui/ui_sectionalviewer.h"
    #endif
#endif
#include "core/utils/system_memutils.hpp"
#include "core/utils/system_utils.hpp"
#include "core/utils/time_utils.hpp"
#include "core/utils/message.hpp"
#include "gui/mainwindow.hpp"
#include "gui/geometryviewer/geometryviewer.hpp"
#include "gui/geometryviewer/cellpane/customcellpanetreewidget.hpp"
#include "gui/geometryviewer/settingpane/settingpane.hpp"
#include "gui/geometryviewer/cell3dexporter.hpp"
#include "gui/geometryviewer/cellcutter.hpp"
#include "gui/sectionalviewer/sectionalviewer.hpp"
#include "gui/io/fileconverter.hpp"



namespace {
#ifdef ENABLE_TCP
QString checkNumArgs(int minimal, int actual, bool acceptMore = false) {
    if(acceptMore) {
        if(actual < minimal) {
            return QString("Number of argument should be " + QString::number(minimal)
                           + " or more. (actual=" + QString::number(actual));
        }
    } else {
        if(actual != minimal) {
            return QString("Number of argument should be " + QString::number(minimal)
                           + ". (actual=" + QString::number(actual));
        }
    }
    return "";
}
#endif
}  // end anonymous namespace


CommandExecutor::CommandExecutor(QObject *parent,
                                 int port,
                                 const QStringList &allowedList,
                                 MainWindow* mainWindow)
    : QObject(parent)
{
    qRegisterMetaType<QString>("QString");
    qRegisterMetaType<QTcpSocket*>("QTcpSocket*");
    tcpCom_ = std::make_unique<TcpCommunicator>(port, allowedList);
    connect(this, &CommandExecutor::returnCommandResult,
            tcpCom_.get(), &TcpCommunicator::handleCommandResult);
    connect(tcpCom_.get(), &TcpCommunicator::dataReceived, this, &CommandExecutor::executeCommand);
    commandFuncMap_ = this->createCommandFuncs(mainWindow);
}

CommandExecutor::~CommandExecutor() {}
void CommandExecutor::startTcpServer() {tcpCom_->startListen();}





// コマンドはcommandname,param1,param2,param3
void CommandExecutor::executeCommand(QTcpSocket *socket, const QString &command, const QStringList &params)
{
//    mDebug() << "Command received ===" << command << params;
    // ここからコマンド実行
    // ただしhelpは特別扱い
    if(command == "help") {
        QString retStr = "TCP command usage:\n command=arg1,arg2,\"arg3\"...\n"
                         " If no argument, \"=\" is not needed. If empty, default values are used.\n";
        for(const auto &p: commandFuncMap_) {
            retStr += p.second.help() + "\n";
        }
        emit returnCommandResult(socket, retStr);
    } else {
        auto it = commandFuncMap_.find(command);
        if(it != commandFuncMap_.end()) {
            QString result = it->second.execute(params);
            emit returnCommandResult(socket, result);
        } else {
            QString message =  QString("Command not found =") + command;
            mDebug() << message;
            emit returnCommandResult(socket, message);
        }
    }
}

#define PAIR(XX) std::make_pair(XX.command(), XX)

std::map<QString, CommandClass> CommandExecutor::createCommandFuncs(MainWindow* mainWindow)
{
    static const QString OK = CommandClass::OK();
    static const QString NG = CommandClass::NG();
#ifdef ENABLE_TCP

#ifndef DISABLE_TAB_2DVIEW
    CommandClass command2D(
                "com2d",
                "Send and execute command(s) for 2D sectional viewer.",
                "string(s)",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(1, params.size(), true);
                    if(!res.isEmpty()) return res;
                    QString command;
                    for(int i = 0; i < params.size(); ++i) {
                        command += (i==0) ? "" : ";";
                        command += params.at(i);
                    }
                    SectionalViewer* sectView = qobject_cast<SectionalViewer*>(mainWindow->tabMap_.at(TABINDEX::SECTIONAL_VIEWER));
                    sectView->ui->lineEditCommand->setText(command);
                    sectView->execCommand();
                    return OK;
                }
    );
#endif

    CommandClass getProcMem(
                "getProcMem",
                "Get memory usage of the viewer process.",
                "none",
                [](const QStringList &params)->QString {
                    auto res = checkNumArgs(0, params.size());
                    return res.isEmpty() ? QString::number(utils::getProcessMemMB()): res;
                }
                );

    CommandClass setActiveTab(
                "setActiveTab",
                "Activate a tab of the argument index.",
                "int",
                [=](const QStringList &params)->QString {
                    auto res = checkNumArgs(1, params.size());
                    if(!res.isEmpty()) return res;
                    bool ok = false;
                    int tabIndex = params.at(0).toInt(&ok);
                    if(!ok) return "parameter should be integer.";
                    mainWindow->ui->tabWidget->setCurrentIndex(tabIndex);
                    return OK;
                }
    );

    CommandClass openFile(
                "openFile",
                "Open a input file. The second argument enables state restoration.",
                "string,(bool[false])",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(1, params.size(), true);
                    if(!res.isEmpty()) return res;
                    bool flag = false;
                    try {
                        if(params.size() >=2 && !params.at(1).isEmpty()) {
                            flag = utils::stringTo<bool>(params.at(1).toStdString());
                        }
                    } catch (std::exception &e) {
                        std::stringstream ss;
                        ss << e.what();
                        return QString::fromStdString(ss.str());
                    }
                    QString inpfile = params.at(0);
                    if(!QFileInfo(inpfile).exists()) {
                        return QString("File \"") + inpfile + "\" not found";
                    } else {
                        mainWindow->openFile(inpfile, flag);
                        return OK;
                    }
                }
    );
    CommandClass closeFile(
                "closeFile",
                "Close the current opened input file.",
                "none",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(0, params.size());
                    if(!res.isEmpty()) return res;
                    mainWindow->closeFile(mainWindow->guiConfig_.restoreState);
                    return OK;
                }
    );
    CommandClass setPointsPerCell(
                "setSamplingPoints",
                "Setting sampling points/cells.",
                "int",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(1, params.size());
                    if(!res.isEmpty()) return res;
                    GeometryViewer* geomView = qobject_cast<GeometryViewer*>(mainWindow->tabMap_.at(TABINDEX::GEOMETRY_VIEWER));
                    geomView->settingPane_->ui->lineEditPointsPerCell->setText(params.at(0));
                    return OK;
                }
    );
    CommandClass drawGeom(
                "drawGeom",
                "Draw 3D geometry.",
                "none",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(0, params.size());
                    if(!res.isEmpty()) return res;
                    GeometryViewer* geomView = qobject_cast<GeometryViewer*>(mainWindow->tabMap_.at(TABINDEX::GEOMETRY_VIEWER));
                    geomView->handleUpdateView();
                    return OK;
                }
    );
    CommandClass exitCom(
                "exit",
                "End execution of application",
                "none",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(0, params.size());
                    if(!res.isEmpty()) return res;
                    mainWindow->close();
                    return OK;
                }
    );

    CommandClass setDefaultCells(
                "setDefaultCells",
                "Setting default visible cells in the 3D viewer.",
                "none",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(0, params.size(), false);
                    if(!res.isEmpty()) return res;
                    GeometryViewer* geomView = qobject_cast<GeometryViewer*>(mainWindow->tabMap_.at(TABINDEX::GEOMETRY_VIEWER));
                    geomView->cellPane_->setDefaultCheck();
                    return OK;
                }
    );

    CommandClass setCellChecks(
                "setCellChecks",
                "Change cells' visibility in the cell tree in the 3D viewer. +cellname or -cellname",
                "string(s)",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(1, params.size(), true);
                    if(!res.isEmpty()) return res;
                    GeometryViewer* geomView = qobject_cast<GeometryViewer*>(mainWindow->tabMap_.at(TABINDEX::GEOMETRY_VIEWER));
                    for(QString cellName: params) {
                        Qt::CheckState state = Qt::Checked;
                        if(cellName.startsWith('-')) {
                            state = Qt::Unchecked;
                            cellName = cellName.mid(1);
                        } else if(cellName.startsWith('+')) {
                            cellName = cellName.mid(1);
                        }
                        auto it = geomView->cellPane_->terminalCellMap_.find(cellName.toStdString());
                        if(it != geomView->cellPane_->terminalCellMap_.end()) {
                            // TODO なんかここでCellTreeWidgetのメンバを使うのは美しくない
                            it->second.first->setCheckState(CellTreeWidget::TERM_CHECKBOX_COLUMN, state);
                        }
                    }
                    return OK;
                }
    );

    CommandClass measureCom(
                "measure",
                "Execute argument command and measure its elaps time (msec).",
                "string",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(1, params.size());
                    if(!res.isEmpty()) return res;
                    // paramsの先頭は実行コマンド全体文字列、例えば "setActiveTab=1"
                    auto comStr = params.at(0);
                    QStringList args = comStr.split('=', Qt::SkipEmptyParts);
                    QString targetCom = args.at(0);
                    QStringList targetParams;
                    if(args.size() >= 2) targetParams = args.at(1).split(',', Qt::SkipEmptyParts);
                    // こいつはメタなコマンドだからここでtargetParamsもdequoteする必要がある。
                    for(QString &str: targetParams) str = QString::fromStdString(utils::dequote(str.toStdString()));
                    auto it = this->commandFuncMap_.find(targetCom);
                    if (it == this->commandFuncMap_.end()) return NG + "Invalid coomand = \"" + targetCom + "\"";
                    utils::SimpleTimer timer;
                    timer.start();
                    QString result = it->second.execute(targetParams);
                    timer.stop();
                    return OK + QString::number(timer.msec()) + ":" + result;
                }
    );
    CommandClass setThreadsCom(
                "setThreads",
                "Set number of threads",
                "int",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(1, params.size());
                    if(!res.isEmpty()) return res;
                    mainWindow->guiConfig_.cuiConfig.numThread = params.at(0).toInt();
                    return OK;
                }
    );
    CommandClass testCom(
                "test",
                "Do nothing (just checking tcp connection).",
                "none",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(0, params.size());
                    if(!res.isEmpty()) return res;
                    return OK;
                }
    );

    CommandClass setWdCom(
                "setWd",
                "Set working directory.",
                "string",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(1, params.size());
                    if(!res.isEmpty()) return res;
                    return QDir::setCurrent(params.at(0)) ? OK : NG;
                }
    );
    CommandClass getWdCom(
                "getWd",
                "Get working directory.",
                "none",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(0, params.size());
                    if(!res.isEmpty()) return res;
                    return QDir::currentPath();
                }
    );


    CommandClass exportGeomPng(
                "exportGeomPng",
                "Export 3D viewer contens in png format. Argument: png file name.",
                "string",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(1, params.size());
                    if(!res.isEmpty()) return res;
                    auto writer = ff::getVtk2DWriter(ff::FORMAT2D::PNG);
                    writer->SetFileName(params.at(0).toStdString().c_str());
                    GeometryViewer* geomView = qobject_cast<GeometryViewer*>(mainWindow->tabMap_.at(TABINDEX::GEOMETRY_VIEWER));
                    vtkRenderWindow *rwindow = geomView->qvtkWidget_->customGetRenderWindow();
                    geomView->qvtkWidget_->customRender();
                    auto w2iFilter = vtkSmartPointer<vtkWindowToImageFilter>::New();
                    w2iFilter->SetInput(rwindow);
                    writer->SetInputData(w2iFilter->GetOutput());
                    w2iFilter->Update();
                    writer->Write();
                    return OK;
                }
    );
    CommandClass exportGeomStl(
                "exportGeomStl",
                "Export *DISPLAYED* cells in stl format. Args:output directory, unite-all-cells flag, and scaling factor.",
                "string, (bool[false]), (float[1.0])",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(1, params.size(), true);
                    if(!res.isEmpty()) return res;
                    // ディレクトリがなければ作る。無いのに作るのに失敗したらエラーを返す。
                    QDir dir(params.at(0));
                    if(!dir.exists()) {
                        QString absPath = dir.absolutePath();
                        if(!dir.mkpath(absPath)) return NG + "Target dir not found nor created.";
                        dir = QDir(absPath);
                        mDebug() << "Target dir = " << absPath << " created.";
                    }
                    bool uniteFlag = false;
                    double factor = 1.0;
                    try {
                        if(params.size() >= 2 && !params.at(1).isEmpty()) uniteFlag = utils::stringTo<bool>(params.at(1).toStdString());
                        if(params.size() >= 3 && !params.at(2).isEmpty()) factor = utils::stringTo<double>(params.at(2).toStdString());
                    } catch (std::exception &e) {
                        return NG + "Invalid parameters. " + e.what();
                    }
                    GeometryViewer* geomView = qobject_cast<GeometryViewer*>(mainWindow->tabMap_.at(TABINDEX::GEOMETRY_VIEWER));
                    OperationInfo opInfo = Cell3DExporter::info();
                    opInfo.numTargets = uniteFlag ? 1 : geomView->displayedCellNames_.size();
                    opInfo.numThreads = mainWindow->guiConfig_.cuiConfig.numThread;
                    opInfo.quiet = mainWindow->guiConfig_.cuiConfig.quiet;
                    auto results = ProceedOperation<Cell3DExporter>(opInfo, ff::FORMAT3D::STL, dir, geomView->cellObjMap_,
                                                                    mainWindow->simulationObj_.simulation()->palette(),
                                                                    std::vector<std::string>(geomView->displayedCellNames_.cbegin(),
                                                                                             geomView->displayedCellNames_.cend()),
                                                                    factor, uniteFlag);
                    if(results.size() != opInfo.numTargets) return NG + "Some cells were not exported.";
                    return OK;
                }
    );

    CommandClass exportSecPng(
                "exportSecPng",
                "Export 2D viewer contens in png format. Argument: png file name.",
                "string",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(1, params.size());
                    if(!res.isEmpty()) return res;
                    SectionalViewer *secView = qobject_cast<SectionalViewer*>(mainWindow->tabMap_.at(TABINDEX::SECTIONAL_VIEWER));
                    if(!secView->pixmap_) return NG + "No image";
                    auto format = ff::FORMAT2D::PNG;
                    QImage img = secView->pixmap_->toImage();
                    img.save(params.at(0), QString::fromStdString(ff::format2DToStr(format)).toLatin1());
                    mDebug() << "File" << params.at(0) << " saved. size=" << img.size() << "foramt=" << ff::format2DToStr(format);

                    return OK;
                }
    );

    CommandClass setCamera(
                "setCamera",
                "Set camera info. Args:position, focuspoint, upvector ",
                "float,float,float,float,float,float,float,float,float,",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(9, params.size());
                    if(!res.isEmpty()) return res;

                    GeometryViewer* geomView = qobject_cast<GeometryViewer*>(mainWindow->tabMap_.at(TABINDEX::GEOMETRY_VIEWER));
                    CameraInfo cam = CameraInfo::fromCamera(geomView->renderer_->GetActiveCamera());
                    std::array<double,9> camArray{
                        cam.posX(), cam.posY(), cam.posZ(),
                        cam.focalX(), cam.focalY(), cam.focalZ(),
                        cam.upX(), cam.upY(), cam.upZ()
                    };
                    try {
                        for(int i = 0; i < params.size(); ++i) {
                            if(!params.at(i).isEmpty()) camArray[i] = utils::stringTo<double>(params.at(i).toStdString());
                        }
                    } catch (std::exception &e) {
                        return NG + "Invalid parameters, " + e.what();
                    }

                    CameraInfo newCamera(camArray);
                    geomView->buttonBar_->setCameraInfo(newCamera, false);
                    return OK;
                }
    );

    CommandClass showCubeAxis(
                "showCubeAxis",
                "Show/hide the cube axis. Args: if true, the cube axis is displayed.",
                "(bool[true])",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(0, params.size(), true);
                    if(!res.isEmpty()) return res;
                    bool flag = true;
                    try {
                        if(params.size() >= 1 && !params.at(0).isEmpty()) flag = utils::stringTo<bool>(params.at(0).toStdString());
                    } catch (std::exception &e) {
                        return NG + "Invalid parameters, " + e.what();
                    }
                    GeometryViewer* geomView = qobject_cast<GeometryViewer*>(mainWindow->tabMap_.at(TABINDEX::GEOMETRY_VIEWER));
                    geomView->settingPane_->showCubeAxes(flag);
                    //buttonBarの方も調整する。将来的には設定はまとめたいが。
                    geomView->buttonBar_->enableGrid(flag);
                    return OK;
                }
    );
    CommandClass showArrowAxis(
                "showArrowAxis",
                "Show/hide the Arrow axis. Args: if true, the arrow axis is displayed.",
                "(bool[true])",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(0, params.size(), true);
                    if(!res.isEmpty()) return res;
                    bool flag = true;
                    try {
                        if(params.size() >= 1 && !params.at(0).isEmpty()) flag = utils::stringTo<bool>(params.at(0).toStdString());
                    } catch (std::exception &e) {
                        return NG + "Invalid parameters, " + e.what();
                    }
                    GeometryViewer* geomView = qobject_cast<GeometryViewer*>(mainWindow->tabMap_.at(TABINDEX::GEOMETRY_VIEWER));
                    geomView->settingPane_->showArrows(flag);
                    geomView->buttonBar_->enableArrows(flag);
                    return OK;
                }
    );
    CommandClass showLegend(
                "showLegend",
                "Show/hide the legend. Args: if true, the legend is displayed.",
                "(bool[true])",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(0, params.size(), true);
                    if(!res.isEmpty()) return res;
                    bool flag = true;
                    try {
                        if(params.size() >= 1 && !params.at(0).isEmpty()) flag = utils::stringTo<bool>(params.at(0).toStdString());
                    } catch (std::exception &e) {
                        return NG + "Invalid parameters, " + e.what();
                    }
                    GeometryViewer* geomView = qobject_cast<GeometryViewer*>(mainWindow->tabMap_.at(TABINDEX::GEOMETRY_VIEWER));
                    geomView->buttonBar_->showMaterialLegend(flag);

                    return OK;
                }
    );
    CommandClass setDrawRegion(
                "setDrawRegion",
                "Set the drawing region. Args: if none, auto adjustment applied, else ximn,xmax,ymin,ymax,zmin,zmax are set.",
                "((float), (float), (float), (float), (float), (float))",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(0, params.size(), true);
                    if(!res.isEmpty()) return res;
                    bool flagAuto = params.isEmpty();
                    GeometryViewer* geomView = qobject_cast<GeometryViewer*>(mainWindow->tabMap_.at(TABINDEX::GEOMETRY_VIEWER));
                    if(flagAuto) {
                        geomView->settingPane_->updatePane(geomView->largestBB());
                        return OK;
                    }
                    std::array<double, 6> regArray;
                    geomView->settingPane_->getRenderingRangeInput(false, &regArray);
                    for(int i = 0; i < params.size(); ++i) {
                        try{
                            if(!params.at(i).isEmpty()) regArray[i] = utils::stringTo<double>(params.at(i).toStdString());
                        } catch(std::exception &e) {
                            return NG + "Invalid parameters, " + e.what();
                        }
                    }
                    geomView->settingPane_->setRenderingRegion(regArray);
                    return OK;
                }
    );
    CommandClass getDrawRegion(
                "getDrawRegion",
                "Get the drawing region. ",
                "none",
                [=](const QStringList &params)->QString{
          mDebug() << "Exec getDrawRegion, param===" << params;
                    auto res = checkNumArgs(0, params.size(), false);
                    if(!res.isEmpty()) return res;
                    try {
                        GeometryViewer* geomView = qobject_cast<GeometryViewer*>(mainWindow->tabMap_.at(TABINDEX::GEOMETRY_VIEWER));
                        std::array<double,6> region;
                        geomView->settingPane_->getRenderingRangeInput(false, &region);
                        QString res;
                        for(const auto &val: region) res += QString::number(val) + ",";
                        res.chop(1);
                        return res;
                    } catch (std::exception &e) {
                        return NG + " " + e.what();
                    }
                }
    );

    CommandClass setCut(
                "setCut",
                "Set a cutting plane Args:direction, visible, sign, position. If you want to cut positive side of x=300 plane, \"setCut=x,true,+,300\"",
                "string, string, float",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(4, params.size());
                    if(!res.isEmpty()) return res;
                    size_t dir = 0;  // 方向は0がx, 2がz
                    bool visible = true;
                    int cuttingSide = 0;  // カットサイドは０：カットなし、正：positive側カット
                    double pos = 0;
                    static const std::unordered_map<char, size_t> strToDir{
                        std::make_pair('x', 0), std::make_pair('X', 0),
                        std::make_pair('y', 1), std::make_pair('Y', 1),
                        std::make_pair('z', 2), std::make_pair('Y', 2),
                    };
                    static const std::unordered_map<char, size_t> signToInt{
                        std::make_pair('+', 1), std::make_pair('-', -1),
                    };

                    try {
                        if(!params.at(0).isEmpty()) dir = strToDir.at(params.at(0).front().toLatin1());
                        if(!params.at(1).isEmpty()) visible = utils::stringTo<bool>(params.at(1).toStdString());
                        if(!params.at(2).isEmpty()) {
                            char sigChar = params.at(2).front().toLatin1();
                            if(sigChar == '+') cuttingSide = 1;
                            if(sigChar == '-') cuttingSide = -1;
                            if (signToInt.find(sigChar) != signToInt.end()) {
                                cuttingSide = signToInt.at(sigChar);
                            }
                        }
                        if(!params.at(3).isEmpty()) {
                            pos = utils::stringTo<double>(params.at(3).toStdString());
                        }
                    } catch (std::exception &e) {
                        return NG + "Invalid parameters, " + e.what();
                    }

                    GeometryViewer* geomView = qobject_cast<GeometryViewer*>(mainWindow->tabMap_.at(TABINDEX::GEOMETRY_VIEWER));

                    std::array<PlaneInfo, 3> planeSet;
                    planeSet.at(dir).visible = visible;
                    planeSet.at(dir).cutting = cuttingSide;
                    planeSet.at(dir).pos = pos;

                    geomView->cellCutter_ = CellCutter(
                                planeSet,
                                geom::BoundingBox(geomView->settingPane_->getGeomConfig().region()),
                                std::array<double, 6>{1, -1, 0, 0, 0, 0}
                                );

//                    GeometryViewerSettings gvSettings = geomView->settingPane_->getGeomConfig();
//                    auto newXyzPlanes = gvSettings.xyzPlaneInfo();
//                    newXyzPlanes[dir].cutting = cuttingSide;
//                    newXyzPlanes[dir].visible = visible;
//                    newXyzPlanes[dir].pos = pos;
//                    gvSettings.setXyzPlaneInfo(newXyzPlanes);
//                    geomView->settingPane_->setGeomConfig(gvSettings);

                    return OK;
                }
    );
    CommandClass saveConf(
                "saveConf",
                "Save configuration to file. args:file name",
                "string",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(1, params.size());
                    if(!res.isEmpty()) return res;
                    std::string fileName = params.at(0).toStdString();
                    if(!fileName.empty()) {
                        std::ofstream ofs(utils::utf8ToSystemEncoding(fileName).c_str());
                        mainWindow->guiConfig_.dumpJson(ofs);
                    }
                    return OK;
                }
    );
    CommandClass loadConf(
                "loadConf",
                "Load configuration from a file. args:file name",
                "string",
                [=](const QStringList &params)->QString{
                    auto res = checkNumArgs(1, params.size());
                    if(!res.isEmpty()) return res;
                    std::string fileName = params.at(0).toStdString();
                    std::ifstream ifs(utils::utf8ToSystemEncoding(fileName).c_str());
                    if(ifs.fail()) {
                        std::stringstream ss;
                        ss << "Config file =" << fileName << "not found.";
                        mWarning() << ss.str();
                        return NG + QString::fromStdString(ss.str());
                    }
                    mainWindow->guiConfig_.merge(GuiConfig::fromJsonString(std::string(std::istreambuf_iterator<char>(ifs),
                                                                std::istreambuf_iterator<char>())));
                    mainWindow->guiColorConfigChanged();
                    mainWindow->guiConfigChanged();
                    return OK;
                }
    );

    static const std::map<QString, CommandClass> funcMap
    {
#ifndef DISABLE_TAB_2DVIEW
        PAIR(command2D),
#endif
        PAIR(openFile),
        PAIR(closeFile),
        PAIR(exitCom),
        PAIR(measureCom),
        PAIR(testCom),
        PAIR(getProcMem),
        PAIR(setActiveTab),
        PAIR(setPointsPerCell),
        PAIR(getWdCom),
        PAIR(drawGeom),
        PAIR(setDefaultCells),
        PAIR(setCellChecks),
        PAIR(setThreadsCom),
        PAIR(setWdCom),
        PAIR(exportGeomPng),
        PAIR(exportGeomStl),
        PAIR(exportSecPng),
        PAIR(setCamera),
        PAIR(showCubeAxis),
        PAIR(showArrowAxis),
        PAIR(showLegend),
        PAIR(setDrawRegion),
        PAIR(setCut),
        PAIR(saveConf),
        PAIR(loadConf),
    };
#else
    static const std::unordered_map<QString, CommandClass> funcMap;
#endif
    return funcMap;
}

#undef PAIR
