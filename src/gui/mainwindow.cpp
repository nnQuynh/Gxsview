/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "mainwindow.hpp"
#include "ui_mainwindow.h"

#include <string>
#include <thread>
#include <vector>

#include <QDir>
#include <QIcon>
#include <QFile>
#include <QFileDialog>
#include <QFont>
#include <QFontDialog>
#include <QIcon>
#include <QList>
#include <QLocale>
#include <QMessageBox>
#include <QMimeData>
#include <QScrollBar>
#include <QSpinBox>
#include <QString>
#include <QTabWidget>
#include <QTextBlock>
#include <QTextStream>
#include <QTimer>
#include <QTranslator>
#include <QUrl>

#include "gui/logcontroller.hpp"
#include "gui/io/fileconverter.hpp"
#include "gui/io/commandclass.hpp"
#include "gui/guiglobals.hpp"
#include "gui/languages.hpp"
#include "gui/settings.hpp"
#ifndef DISABLE_TAB_INPUT
#include "gui/inputviewer/inputviewer.hpp"
#endif

#include "core/image/cellcolorpalette.hpp"
#include "core/material/material.hpp"
#include "core/option/config.hpp"
#include "core/utils/message.hpp"
#include "core/utils/system_utils.hpp"
#include "core/utils/system_memutils.hpp"
#include "gui/geometryviewer/geometryviewer.hpp"
#include "gui/sectionalviewer/sectionalviewer.hpp"
#include "gui/subdialog/licensedialog.hpp"
#include "gui/subdialog/messagebox.hpp"
#include "gui/subdialog/fontselectdialog.hpp"
#include "gui/utils/guiutils.hpp"
#include "gui/xsviewer/xsviewer.hpp"
#include "gui/memoryindicator.hpp"
#include "gui/config/guiconfigdialog.hpp"



namespace {
const int MAX_LOG_LINES = 1000;
const int MAX_FONT_POINT = 50;
const int MIN_FONT_POINT = 5;
constexpr char ENGLISH_LOCALE_NAME[] = "en";


//constexpr int TABINDEX_GEOMETRY_VIEWER = 0;
//constexpr int TABINDEX_SECTIONAL_VIEWER = 1;
//constexpr int TABINDEX_XS_VIEWER = 2;
//constexpr int TABINDEX_INPUT_VIEWER = 3;


std::string jsonKeyFromTabIndex(int index) { return std::string("TAB_") + std::to_string(index);}

}  // end anonymous namespace



MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow), fileOpenSucceeded_(false),prevActiveTabIndex_(0)
{
	 ui->setupUi(this);
     setAcceptDrops(true);
     if(guiConfig_.port > 0) {
         this->setFocusPolicy(Qt::NoFocus);
         this->setAttribute(Qt::WA_ShowWithoutActivating);
     }
     QString logoFile ="gxsview_logo.svg";
#ifdef CREATE_PHITSVIEW
     ui->action_LoadConfigFile->setVisible(false);
     ui->action_SaveConfigFile->setVisible(false);
     logoFile = "phig3d_logo.svg";
#endif
     this->setWindowIcon(QIcon("://logo/"+logoFile));
     ui->tabWidget->setTabPosition(QTabWidget::West);
     QTabBar *bar = ui->tabWidget->tabBar();
     // icon original sizeは　180:160 = 9:8
     bar->setIconSize(QSize(70, 75));
}



void MainWindow::init(const QString &initialFileName)
{
	ui->splitter->setOpaqueResize(false);
	ui->plainTextEditForLog->setMaximumBlockCount(MAX_LOG_LINES);
    higlighter_ = new LogHighlighter(ui->plainTextEditForLog->document(), global::isDarkTheme);

    // このクラスではfont変更とguiConfig変更に差はない
    connect(this, &MainWindow::fontChanged, this, [=](){applyFontChangeToWidget();});


    // ############ Tabs
    // 3D Viewer
#ifndef DISABLE_TAB_3DVIEW
    GeometryViewer *geometryViewer = new GeometryViewer(nullptr, "3D", &guiConfig_);
    // !!! tabWidgetへ所有権が移るのでaddTabしたtabItemをdeleteする場合は、先にtabWidgetから取り除く必要がある。!!!
    ui->tabWidget->addTab(geometryViewer, QIcon("://icon/svg/3d.svg"), "");
    tabMap_[TABINDEX::GEOMETRY_VIEWER] = geometryViewer;
    connect(this, &MainWindow::requestUpdateGeometryViewer, [=](){geometryViewer->updateView(false, false);});
    connect(this, &MainWindow::guiConfigChanged, geometryViewer, &GeometryViewer::handleGuiConfigChanged);
    connect(geometryViewer, &GeometryViewer::requestReloadRootFile, this, &MainWindow::reloadRootFile);
    connect(geometryViewer, &GeometryViewer::requestEnableAutoStateSave, this, [=](bool flagEnable){
        guiConfig_.restoreState = flagEnable;
        if(!flagEnable) {
            auto stateFile = gutils::stateFileName(currentInputFilePath_);
//            mDebug() << "Removing auto saved file ===" << stateFile << " and automatic save/restore is disabled.";
            QFile::remove(stateFile);
        }
    });
#endif
    // 2D Viewer
#ifndef DISABLE_TAB_2DVIEW
    SectionalViewer *sectionalViewer = new SectionalViewer(nullptr, "2D", &guiConfig_);
    ui->tabWidget->addTab(sectionalViewer, QIcon("://icon/svg/2d.svg"), "");
    tabMap_[TABINDEX::SECTIONAL_VIEWER] = sectionalViewer;
    connect(sectionalViewer, SIGNAL(localNumThreadsChanged(int)), this, SLOT(updateGlobalNumThreads(int)));
#endif

    // XS Viewer
#ifndef DISABLE_TAB_XSVIEW
    XsViewer *xsViewer = new XsViewer(nullptr, "Xs", &guiConfig_);
    ui->tabWidget->addTab(xsViewer, QIcon("://icon/svg/xs.svg"), "");
    tabMap_[TABINDEX::XS_VIEWER] = xsViewer;
#endif

    // Input editor
#ifndef DISABLE_TAB_INPUT
    InputViewer *inputViewer = new InputViewer(nullptr, "Inp",  &guiConfig_);
    ui->tabWidget->addTab(inputViewer, QIcon("://icon/svg/input.svg"), "");
    tabMap_[TABINDEX::INPUT_VIEWER] = inputViewer;
    connect(this, &MainWindow::guiConfigChanged, inputViewer, &InputViewer::handleGuiConfigChanged);
#endif


    // common slots among tabs
    for(const auto& tabItem: tabMap_) {
        connect(this, &MainWindow::fontChanged, tabItem.second, &TabItem::handleFontChanged);
    }


    // ##### StatusBar
    // Log widgets are implemented in the status bar.
    auto logController = new LogController(nullptr, false);
    connect(logController, &LogController::requestHideLog, ui->plainTextEditForLog, &QPlainTextEdit::setHidden);
    connect(logController, &LogController::requestClearLog, ui->plainTextEditForLog, &QPlainTextEdit::clear);
    ui->statusBar->addWidget(logController);
    auto totMem = utils::getTotalMemMB();
    if(totMem > 0 && utils::getProcessMemMB() > 0) {
        auto memoryIndicator = new MemoryIndicator(totMem);
        connect(this, &MainWindow::fontChanged, memoryIndicator, &MemoryIndicator::handleFontChanged);
        ui->statusBar->addPermanentWidget(memoryIndicator);
        QTimer::singleShot(10, this, [=](){memoryIndicator->startMonitor();});
    }

#ifdef QT_NO_DEBUG
    // Release の場合はこれ。
    ui->action_Close->setVisible(false);  // メインメニューのcloseはreleaseでは不要なので隠す
    ui->plainTextEditForLog->hide();

#else
    // debug
    ui->plainTextEditForLog->show();
#endif
    logController->setStatusHidden(ui->plainTextEditForLog->isHidden());



    // ############ Menu
    ui->menu_Edit->setDisabled(true);
    ui->menu_Export3D->setDisabled(true);
    ui->action_ToRasterGraphics->setDisabled(true);
    ui->action_ToVectorGraphics->setDisabled(true);
    ui->action_ToTextData->setDisabled(true);
	/*
     * Menu-Tab interaction (enable/disable)
	 * 3Dtab: 3d, raster
	 * 2Dtab: raster
	 * xstab: raster, vector, csv
	 */
#ifndef DISABLE_TAB_3DVIEW
	connect(geometryViewer, &GeometryViewer::tabFocused,
			this, [=](bool flag) {
				ui->menu_Export3D->setEnabled(flag);
                ui->action_ToRasterGraphics->setEnabled(flag);
			});
#endif

#ifndef DISABLE_TAB_2DVIEW
	connect(sectionalViewer, &SectionalViewer::tabFocused,
			this, [=](bool flag) {
                ui->action_ToRasterGraphics->setEnabled(flag);
            });
#endif
#ifndef DISABLE_TAB_XSVIEW
	connect(xsViewer, &XsViewer::tabFocused,
			this,[=](bool flag) {
                ui->action_ToRasterGraphics->setEnabled(flag);
                ui->action_ToVectorGraphics->setEnabled(flag);
                ui->action_ToTextData->setEnabled(flag);
			});
#endif
#ifndef DISABLE_TAB_INPUT
	connect(inputViewer, &InputViewer::tabFocused,
			this, [=](bool flag) {
				ui->menu_Edit->setEnabled(flag);
				ui->menu_Export->setDisabled(flag);
			});

    // Edit menu
    connect(ui->action_Save, &QAction::triggered, inputViewer, &InputViewer::handleSaveAction);
    connect(ui->action_ReloadCurrentInput, &QAction::triggered, inputViewer, &InputViewer::handleReloadAction);
    connect(ui->action_Cut, &QAction::triggered, inputViewer, &InputViewer::handleCutAction);
    connect(ui->action_Copy, &QAction::triggered, inputViewer, &InputViewer::handleCopyAction);
    connect(ui->action_Paste,  &QAction::triggered, inputViewer, &InputViewer::handlePasteAction);
    connect(ui->action_Find,  &QAction::triggered, inputViewer, &InputViewer::handleFindAction);
    connect(ui->action_Undo,  &QAction::triggered, inputViewer, &InputViewer::handleUndoAction);
    connect(ui->action_Redo,  &QAction::triggered, inputViewer, &InputViewer::handleRedoAction);
    connect(ui->action_CommentRegion, &QAction::triggered, inputViewer, &InputViewer::handleCommentRegionAction);
    connect(inputViewer, &InputViewer::inputViewerRedoAvailable, this, [=](bool b){ui->action_Redo->setEnabled(b);});
    connect(inputViewer, &InputViewer::inputViewerUndoAvailable, this, [=](bool b){ui->action_Undo->setEnabled(b);});
#endif
    // ######## Appearance
    // theme
	connect(ui->action_DefaultTheme, &QAction::triggered, [=](){applyTheme(QString());});
	QDir cssDir("://css");
	for(auto &cssName: cssDir.entryList()) {  // themeはリソースファイルをスキャンして追加
		auto themeAction = new QAction(cssName, this);
		connect(themeAction, &QAction::triggered, [=](){applyTheme(cssName);});
		ui->menu_Theme->addAction(themeAction);
	}
    this->setDefaultStyleSheet(true);

    // ###  Lang
    // Initail language == system default lang.
    // language file name should be "gui_$LANGNAME.qm" like "gui_ja.qm" for Japanese.
    // ### Set initial language from system locale
    QString systemLocaleName = QLocale::system().name();		// "ja_JP"
	systemLocaleName.truncate(systemLocaleName.lastIndexOf('_')); // "ja"
    mDebug() << "Detected system language name =" << systemLocaleName;

    QString initialLangFile = QString("://lang/gui_") + systemLocaleName + ".qm";  // gui_ja.qm
    if(QFile::exists(initialLangFile)) {
        currentLanguage_ = systemLocaleName;
        translator_.load(initialLangFile);
    } else {
        if(systemLocaleName != ENGLISH_LOCALE_NAME)
        mDebug() << "No language file found for \"" << systemLocaleName << "\"."
                 << "GUI widgets are displayed in English.";
    }
    QApplication::installTranslator(&translator_);

    // # Connect default action.
    connect(ui->action_DefaultLang, &QAction::triggered, [=](){loadLanguage("en");});
    // ### Create menus from language filenames.
    QDir langDir("://lang");
    // langFileName: gui_ja.qm, langname: ja,  general language name: japanese
	for(auto &langFileName: langDir.entryList()) {
		QString langName = QString::fromStdString(fileToLangName(langFileName.toStdString()));
		auto langAction = new QAction(QLocale::languageToString(QLocale(langName).language()), this);
		connect(langAction, &QAction::triggered, [=](){loadLanguage(langName);});
		ui->menu_Language->addAction(langAction);
	}

    // Font
    connect(ui->actionFontExpand, &QAction::triggered, [=](){setBiggerFont();});
    connect(ui->actionFontShrink, &QAction::triggered, [=](){setSmallerFont();});
    connect(ui->actionChange_font, &QAction::triggered, [=](){
        FontSelectDialog fsd(this);
        auto result = fsd.exec();
        if(result) {
            settings::saveEditorFont(fsd.getEditorFont());
            settings::saveUiFont(fsd.getUiFont());
            emit fontChanged();
        }
    });



    // ####################### Menu
    // ### File Menu
	connect(ui->action_Open, &QAction::triggered,
            [=](){
				// file読み込み中はファイル読み込みアクションを無効化する。
				ui->action_Reload->setDisabled(true);
				ui->action_Open->setDisabled(true);
                this->setDisabledTabs(true);
#ifndef DISABLE_TAB_INPUT
                if(inputViewer->confirmUnsavedFiles()) {
                    openFileWithDialog();
                }
#else
                openFileWithDialog();
#endif
				ui->action_Reload->setDisabled(false);
				ui->action_Open->setDisabled(false);
                this->setDisabledTabs(false);
			});
    connect(ui->action_Close, &QAction::triggered, this, [=](){
        this->closeFile(guiConfig_.restoreState);
    });
    connect(ui->action_Reload, &QAction::triggered, this, &MainWindow::reloadRootFile);
    connect(ui->action_SaveState, &QAction::triggered, [=](){
        QString stateFilter = tr("state file *.") + global::STATEFILE_SUFFIX + "(*." + global::STATEFILE_SUFFIX + ")";
        QString defaultFileName = gutils::stateFileName(this->currentInputFilePath_);
        QString stateFileName = QFileDialog::getSaveFileName(this, tr("Save state to a file"), defaultFileName, stateFilter + tr(";; All files (*.*)"));
        // 手動状態保存の場合第2引数をtrueにしてMC入力ファイル名を保存する。
        if(!stateFileName.isEmpty()) saveState(stateFileName, true);
    });
    connect(ui->action_LoadState, &QAction::triggered, [=](){
        QString stateFilter = tr("state file *.") + global::STATEFILE_SUFFIX + "(*." + global::STATEFILE_SUFFIX + ")";
        QString defaultFileName = gutils::stateFileName(this->currentInputFilePath_);
        QString stateFileName = QFileDialog::getOpenFileName(this, tr("Open state file"), defaultFileName, stateFilter + tr(";; All files (*.*)"));
        if(stateFileName.isEmpty()) return;
        restoreFromFile(stateFileName);
    });
    connect(ui->action_ClearStateFile, &QAction::triggered, [=](){
        removeStateFile();
    });
    connect(ui->action_Quit, &QAction::triggered, [=](){this->close();});


    // ### Export menu
#ifndef DISABLE_TAB_3DVIEW
	connect(ui->action_vtp, &QAction::triggered, [=](){geometryViewer->exportTo(ff::FORMAT3D::VTP);});
	connect(ui->action_vtk, &QAction::triggered, [=](){geometryViewer->exportTo(ff::FORMAT3D::VTK);});
	connect(ui->action_ply, &QAction::triggered, [=](){geometryViewer->exportTo(ff::FORMAT3D::PLY);});
	connect(ui->action_stl, &QAction::triggered, [=](){geometryViewer->exportTo(ff::FORMAT3D::STL);});
#endif
    connect(ui->action_ToRasterGraphics, &QAction::triggered,
			this, [=](){qobject_cast<TabItem*>(ui->tabWidget->currentWidget())->exportToRasterGraphics();});
    connect(ui->action_ToVectorGraphics, &QAction::triggered,
            this, [=](){qobject_cast<TabItem*>(ui->tabWidget->currentWidget())->exportToVectorGraphics();});
#ifndef DISABLE_TAB_XSVIEW
    connect(ui->action_ToTextData, &QAction::triggered, this, [=](){xsViewer->exportToTextData();});
#endif

    // ### Tools menu
	connect(ui->action_Configuration, &QAction::triggered,
			this, [=]()
            {
                conf::Config::matcolor_map_type initialMap, defaultMap;
                if(simulationObj_.simulation()) {
                    initialMap = simulationObj_.simulation()->palette()->colorMap();
                    defaultMap = simulationObj_.simulation()->defaultPalette()->colorMap();
                }
                auto oldGconf = guiConfig_;
                guiConfig_ = gconf::GuiConfigDialog::getGuiConfig(guiConfig_, initialMap, defaultMap);
                // 直接描画に使う色データはsimulasion::palette_で、
                // guiConfigChangedを受けるとSimulationObjectクラスがsimulation::palette_に反映させる。
                // 2箇所で色データを保持するのは設計としては愚劣ではある。

                // 色変更はそれなりに重い処理になり得るのでguiConfigChangedから分離してチェックの上emitする。
                if(!gconf::GuiConfig::isSameColor(guiConfig_, oldGconf)) {
                    emit guiColorConfigChanged();
                }
                // 将来的にguiConfigに応じた重い処理(色変更以外)が入ったらまた分離する必要はあるかもしれない。
                emit guiConfigChanged();
			});
    connect(ui->action_SaveConfigFile, &QAction::triggered,
            this, [=]()
            {
                std::string fileName = QFileDialog::getSaveFileName(this).toStdString();
                if(!fileName.empty()) {
                    std::ofstream ofs(utils::utf8ToSystemEncoding(fileName).c_str());
                    guiConfig_.dumpJson(ofs);
                }
            });
    connect(ui->action_LoadConfigFile, &QAction::triggered,
            this, [=]()
            {
                std::string fileName = QFileDialog::getOpenFileName(this).toStdString();
                if(!fileName.empty()) {
                    std::ifstream ifs(utils::utf8ToSystemEncoding(fileName).c_str());
                    if(ifs.fail()) {
                        mWarning() << "Config file =" << fileName << "not found.";
                        return;
                    }
                    // The config file may be partially missing, so merge it instead of overwriting it.
                    // If overwriting it, colormap would be partially missing. This cause error.
                    guiConfig_.merge(gconf::GuiConfig::fromJsonString(std::string(std::istreambuf_iterator<char>(ifs),
                                                                std::istreambuf_iterator<char>())));
//                    applyGuiConfigToWidget(); guiConfigChangedはすでにapplyGuiConfigToWidgetにconnectされている。
                    emit guiConfigChanged();
                }
            });


    // ### help
    connect(ui->action_Version, &QAction::triggered, this, &MainWindow::showSystemInfo);
	connect(ui->action_License, &QAction::triggered, this, &MainWindow::showLicense);



    // ########## Event propagation from SimulationObject.
	// SimulationObjectからのイベント伝搬 signal/slot
#ifndef DISABLE_TAB_3DVIEW
    connect(&simulationObj_, &SimulationObject::simulationChanged,
            geometryViewer, &GeometryViewer::updateSimulationDataX);
    connect(&simulationObj_, &SimulationObject::requestOpenTrackFile,
//            this, [](std::pair<inp::ptrack::FORMAT, std::string> p){assert(!"DEBUG_END");});
            geometryViewer, &GeometryViewer::openTrackFile);
#endif
#ifndef DISABLE_TAB_2DVIEW
	connect(&simulationObj_, &SimulationObject::simulationChanged,
            sectionalViewer, &SectionalViewer::updateSimulationData);
#endif
#ifndef DISABLE_TAB_XSVIEW
	connect(&simulationObj_, &SimulationObject::simulationChanged,
			xsViewer, &XsViewer::updateSimulationData);
#endif
#ifndef DISABLE_TAB_INPUT
    // 入力ファイルが読み込まれたらシグナルを出すのでinputViewerへ伝える。
    connect(&simulationObj_, &SimulationObject::fileOpenSucceeded,
            inputViewer, &InputViewer::receiveOpenedFileName);
#endif
	// config変更もsimulationObj経由で伝える
    connect(this, &MainWindow::guiColorConfigChanged,
			&simulationObj_, &SimulationObject::handleGuiConfigChanged);
#ifndef    DISABLE_TAB_3DVIEW
	connect(&simulationObj_, &SimulationObject::requestUpdateCellColor,
            geometryViewer, &GeometryViewer::updateDisplayedCellsColor);
#endif

	// グローバルなログ転送クラスからのログをlineEdit表示する
    connect(&global::logFwd, &LogForwarder::fatalMessage, this, &MainWindow::printLog);
	connect(&global::logFwd, &LogForwarder::logMessage, this, &MainWindow::printLog);
#ifndef DISABLE_TAB_INPUT
    // fatalメッセージは当該箇所表示のためにInputVeiwwerへも流す
    connect(&global::logFwd, &LogForwarder::fatalMessage, inputViewer, &InputViewer::receiveFatalLog);
#endif
    // quietモードでなければ描画終了でwindowsをアクティブにする。
#ifndef    DISABLE_TAB_3DVIEW
    if(!guiConfig_.cuiConfig.quiet) connect(geometryViewer, &GeometryViewer::updateGeomViewFinished, this, [=](){raise();activateWindow();});
#endif
#ifndef DISABLE_TAB_2DVIEW
    if(!guiConfig_.cuiConfig.quiet) connect(sectionalViewer, &SectionalViewer::updateSectViewFinished, this, [=](){raise();activateWindow();});
#endif

	// GUIの初期値調整。と引数で指定されている場合の初期入力ファイル読み込み
    // メインループで実行するためsingleShotする。
    QTimer::singleShot(10, [=](){

        double ratio = 0.8;
		int h = ui->centralWidget->size().height();
		QList<int> szs{static_cast<int>(h*ratio), static_cast<int>(h*(1-ratio))};
		ui->splitter->setSizes(szs);

        if(initialFileName.isEmpty()) return;
        // initialFileNameはフルパス化する。
        auto argFileName =QFileInfo(QDir("."), initialFileName).absoluteFilePath();

        if(!isStateFile(initialFileName)) {
            openFile(argFileName, guiConfig_.restoreState);
        } else {
            restoreFromFile(argFileName);
        }

        // tabのサイズ調整は最初にactiveになった時に実行する実行する。
        // コンストラクタではまだタブの中身が無いのでサイズ調整は実行できない。

	});

    // Call tab init func whenever the displayed tab is changed.
    connect(ui->tabWidget, &QTabWidget::currentChanged,
            [=](int index){
                auto it = tabMap_.find(index);
                if(it != tabMap_.end())it->second->activate();
            });


    // Hide log widget in the release build.
    this->applyFontChangeToWidget();
    emit fontChanged();
    this->setDisabledTabs(true);

}  // end Mainwindow::init


MainWindow::~MainWindow() {delete ui;}

void MainWindow::emitGuiConfigChanged()
{
    mDebug() << "emitGuiConfigChanged!!!!!1";
    emit guiConfigChanged();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    this->closeFile(guiConfig_.restoreState);
    QMainWindow::closeEvent(event);
    // ここでリソースしなければならない。
    // QThreadエラーを出さずにMainWindowのデストラクタを呼ぶ方法がわからない。
    // 故にMainWindowクラスでリソース確保するときには十分注意すること。
    ui->tabWidget->clear();  // tabitemはdeleteされない
    for(auto &tp: tabMap_) {
//        mDebug() << "deleteing tab index = " << tp.first << "name ===" << tp.second->tabText();
        delete tp.second;
    }
}



void MainWindow::readSimulationObjectFromFile()
{
    this->simulationObj_.clear();

#ifndef FATAL_ABORT
   try {
#endif
        this->simulationObj_.readFile(currentInputFilePath_.toStdString(), &guiConfig_);
		// ファイル読み取りに成功したらtabは先頭(3Dviewerを想定)をcurrentにする
        if(currentInputFilePath_ != prevInputFilePath_) ui->tabWidget->setCurrentIndex(TABINDEX::GEOMETRY_VIEWER);
        fileOpenSucceeded_ = true;
#ifndef FATAL_ABORT
    } catch (std::exception &e) {
        fileOpenSucceeded_ = false;
        std::string message;
        std::string whatMessage = e.what();
        std::smatch sm;
        static const std::regex locationRegex(utils::LOCATION_REGEX_STR); // LOCATION_REGEX_STR[] = "!LOCATION!= *\"(.*?):(\\d+)\""
        if(std::regex_search(whatMessage, sm, locationRegex)) {
            message = sm.str(1) + ":" + sm.str(2) + "\n\n";
            whatMessage.erase(sm[0].first, sm[0].second);
            message +=  whatMessage;
        } else {
            message = whatMessage;
        }

        // TCP接続有効時には
        // ・クリティカルダイアログは出さないし、Inputviewerを表示したりもしない。
        // ・Fatalメッセージは出す。
        if(guiConfig_.port < 0) {
            GMessageBox::critical(Q_NULLPTR, QString::fromStdString(message), true);
            // エラー処理(発生箇所のinputViewerへの伝搬など)のためmFatalを呼ぶが終了はさせない。
            try {mFatal(e.what());} catch (...) {}
            this->simulationObj_.clear();
            // エラー発生時にはInputViewerをcurrentにする。
            ui->tabWidget->setCurrentIndex(ui->tabWidget->count()-1);
        } else {
            this->simulationObj_.clear();
            try {mFatal(e.what());} catch (...) {}
        }
        // エラー発生時には、状態ファイルの削除、状態保存の無効化を実行する。
        this->removeStateFile();
    }
#endif


	// 読み取りに成功したらタイトルを変更する。
    this->setWindowTitle(QFileInfo(currentInputFilePath_).fileName());

	if(guiConfig_.cuiConfig.verbose && simulationObj_.simulation()) {
		mDebug() << "Input data:";
		mDebug() << simulationObj_.simulation()->finalInputText();
	}
}


bool isDark(const QString &css)
{
	static const QRegExp widBgReg(R"(QWidget\s*\{([^{}]*)\})", Qt::CaseInsensitive);
	int pos = widBgReg.indexIn(css, 0);
	if(pos != -1) {
		static const QRegExp bgReg(R"(background-color:\s*(#.*);)", Qt::CaseInsensitive);
		pos = bgReg.indexIn(widBgReg.cap(1));
		if(pos != -1) {
			QColor col(bgReg.cap(1));
			//mDebug() << "colorStr===" << bgReg.cap(1);
			//mDebug() << "color===" << col.red() << col.green() << col.blue() << "v=" << col.value();
			return col.value() < 255*0.5;
		}
	}
	// widgetのbg色指定なしは非dark
	return false;
}



void MainWindow::applyTheme(const QString &themeName)
{
	//mDebug() << "Enter apply Theme !!!!! confirmFontSize===" << updateFontSize;
    currentTheme_ = themeName;
	//global::isDarkTheme = (currentTheme_.indexOf("dark", 0, Qt::CaseInsensitive) != -1);

	// isDark(css)はcss文字列が判明しないとdarkかどうかわからない。
	QString cssString;
	if(currentTheme_.isEmpty()) {
		global::isDarkTheme = isDark(cssString);
		emit requestChangeStyleSheet(cssString);
	} else {
		// cssファイルは "themeName"/style.qss
		QFile cssFile("://css/" + currentTheme_ + "/style.qss");
		if (cssFile.open(QFile::ReadOnly | QFile::Text)) {
			QTextStream ts(&cssFile);
			cssString = ts.readAll();
			global::isDarkTheme = isDark(cssString);
			emit requestChangeStyleSheet(cssString);
		} else {
			mWarning() << "Stylesheet = " << cssFile.fileName() << " not found.";
		}
	}
    // NOTE テーマを設定するとフォントサイズが小さくなることがあるので再度フォントサイズを設定する。
    //if(updateFontSize) this->setFontSize(this->font().pointSize());
}

// languageNameはja, en等
void MainWindow::loadLanguage(QString languageName)
{
//    mDebug() << "Enter loadLanguage! current ===" << currentLanguage_ << " newLang===" << languageName;
	if(languageName == currentLanguage_) return;

//    mDebug() << "checking lang===" << languageName;
    if(languageName == ENGLISH_LOCALE_NAME) {
		qApp->removeTranslator(&translator_);
		currentLanguage_ = languageName;
    } else {
		QString languageFileName = "://lang/gui_" + languageName + ".qm";
        if(QFile::exists(languageFileName)) {
            translator_.load(languageFileName);
            qApp->removeTranslator(&translator_);
            QLocale locale(languageName);
            QLocale::setDefault(locale);
            mDebug() << "Loading language = " << QLocale::languageToString(locale.language());
			qApp->installTranslator(&translator_);
			currentLanguage_ = languageName;
		} else {
            mWarning() << "No language file found =" << languageFileName << ", no translation applied.";
		}
    }
}



void MainWindow::retranslate()
{
    // macOSでは
//    auto menuBar = this->menuBar();
//    menuBar->addAction(menuBar->me);
	ui->retranslateUi(this);
	for(auto &item: tabMap_) {
		//  NOTE 自分で作成したクラスはui->translateUiできないので手動で作業
		(item.second)->retranslate();
//        ui->tabWidget->setTabText(item.first, QApplication::translate("MainWindow", (item.second)->tabText().toLatin1(), Q_NULLPTR));
    }
}

void MainWindow::setDisabledTabs(bool flag)
{
    for(const auto & tabPair: tabMap_) tabPair.second->setDisabled(flag);
}

void MainWindow::closeFile(bool doSaveState)
{
//    mDebug() << "Enter closeFile, doSaveState===" << doSaveState << "openSucceeded?===" << fileOpenSucceeded_;
    prevActiveTabIndex_ = ui->tabWidget->currentIndex();
    prevInputFilePath_ = currentInputFilePath_;

    auto stateFileName = gutils::stateFileName(currentInputFilePath_);
    // 自動状態保存の場合、saveState第2引数をfalseにしてMC入力ファイル名を含めない。
    if(doSaveState && !stateFileName.isEmpty() && fileOpenSucceeded_) {
//        mDebug() << "Closing file. save state = " << doSaveState;
        saveState(stateFileName, false);
    }
    for(auto &tabPair: tabMap_) tabPair.second->closeTab();
    currentInputFilePath_.clear();
    ui->action_SaveState->setDisabled(true);
    simulationObj_.clear();
}

void MainWindow::reloadRootFile()
{
#ifndef DISABLE_TAB_INPUT
    InputViewer *inputViewer = static_cast<InputViewer*>(tabMap_[TABINDEX::INPUT_VIEWER]);
    if(!inputViewer->confirmUnsavedFiles()) return;
#endif

    // ファイルを再読込する場合、一部の設定は初期化する必要がある。
    auto sim = simulationObj_.simulation();
    if(sim) guiConfig_.cuiConfig.colorMap = sim->palette()->colorMap(true);
    auto inputFileName = currentInputFilePath_; // closeFile() clears currentInputFile_.
    closeFile(guiConfig_.restoreState);
    openFile(inputFileName, guiConfig_.restoreState);
    ui->action_Reload->setDisabled(false);
    ui->action_Open->setDisabled(false);
}

#include "gui/settings.hpp"

void MainWindow::openFileWithDialog()
{
    QString dirName = settings::loadLastOpenedFolderName();
    QString inputFileName = QFileDialog::getOpenFileName(this, "Open file", dirName);
    if(inputFileName.isEmpty()) return;
    // Do not close file before the next input file is confirmed.
    closeFile(guiConfig_.restoreState);

    if(!isStateFile(inputFileName)) {
        openFile(inputFileName, guiConfig_.restoreState);
    } else {
        // 入力ファイルオープンに伴う状態復元は自動復元とみなして、入力ファイルは状態ファイルからは復元しない
        restoreFromFile(inputFileName);
    }
}

void MainWindow::showLicense() {LicenseDialog(this).exec();}

#include "subdialog/systeminfodialog.hpp"
void MainWindow::showSystemInfo()
{
    auto sysDialog = new SystemInfoDialog(this);
    sysDialog->exec();
}

void MainWindow::updateGlobalNumThreads(int num) {guiConfig_.cuiConfig.numThread = num;}

#include <QThread>
#include <QApplication>
#include <QMetaObject>
void MainWindow::setGlobalStyleSheet(QString css) {qApp->setStyleSheet(css);}
void MainWindow::exportTabToRaster() {qobject_cast<TabItem*>(ui->tabWidget->currentWidget())->exportToRasterGraphics();}
void MainWindow::exportTabToVector() {qobject_cast<TabItem*>(ui->tabWidget->currentWidget())->exportToVectorGraphics();}
void MainWindow::showStatusMessage(QString str) {ui->statusBar->showMessage(str);}
void MainWindow::printLog(QSharedPointer<std::string> strP)
{
    ui->plainTextEditForLog->appendPlainText(QString::fromStdString(*(strP.data())));
}

int getBiggerPtSize(const QFont &qf)
{
    int currentPoint = qf.pointSize();
    if(currentPoint >= MAX_FONT_POINT) return currentPoint;
    return currentPoint + std::max(1, static_cast<int>(currentPoint*1.1 - currentPoint));
}
int getSmallerPtSize(const QFont &qf)
{
    int currentPoint = qf.pointSize();
    if(currentPoint <= MIN_FONT_POINT) return currentPoint;
    return currentPoint - std::max(1, static_cast<int>(currentPoint - currentPoint*0.9));
}

void MainWindow::setBiggerFont()
{
    namespace st = settings;
    QFont newEditorFont = st::loadEditorFont();
    newEditorFont.setPointSize(getBiggerPtSize(newEditorFont));
    settings::saveEditorFont(newEditorFont);

    QFont newUiFont = st::loadUiFont();
    newUiFont.setPointSize(getBiggerPtSize(newUiFont));
    settings::saveUiFont(newUiFont);

    emit fontChanged();
}

void MainWindow::setSmallerFont()
{
    namespace st = settings;
    QFont newEditorFont = st::loadEditorFont();
    newEditorFont.setPointSize(getSmallerPtSize(newEditorFont));
    settings::saveEditorFont(newEditorFont);

    QFont newUiFont = st::loadUiFont();
    newUiFont.setPointSize(getSmallerPtSize(newUiFont));
    settings::saveUiFont(newUiFont);

    emit fontChanged();
}

// デフォルトでタブの色を設定しないとmacでは下が透けてしまう
// flagがfalseならcssをクリアするだけ
void MainWindow::setDefaultStyleSheet(bool flag)
{
    if(!flag) {
        ui->tabWidget->setStyleSheet("");
	}
//Qt5.12でmojaveでの表示が改善して背景を設定しなくても良くなるかとおもったらそんなことはなかった。
	else {
#if defined __APPLE__
		auto selected = QWidget::palette().color(QPalette::Highlight);
		auto bdColor = QWidget::palette().color(QPalette::Midlight);
		auto bgColor = QWidget::palette().color(QPalette::Window);
		auto fgColor = QWidget::palette().color(QPalette::WindowText);

		QString css = "QTabBar::tab {"
				"color: " + fgColor.name() + ";"
				"border: 0.5px solid " + bdColor.name() + ";"
				"background-color: " + bgColor.name() + ";"   // #323232
			"}\n";

		// TODO macとlinuxでwidgetのバックグラウンド色は違っていて、macでは別にselectedも白くならない。
		//     macのデフォルトのselectedは青色。まあどうてもいいけど。
		css += "QTabBar::tab:selected {"
				 "background-color: " + selected.name() + ";"
				"}";
		ui->tabWidget->setStyleSheet(css);
#endif  // end __APPLE_
    }
}

void MainWindow::removeStateFile() const
{
    auto stateFile = gutils::stateFileName(currentInputFilePath_);
    QFile::remove(stateFile);
    mDebug() << "Statefile \"" << stateFile << "\" removed.";
}

void MainWindow::saveState(const QString &stateFileName, bool includingMcInputName) const
{
    std::ofstream ofs(utils::utf8ToSystemEncoding(stateFileName.toStdString()).c_str());
    ofs << json(includingMcInputName).serialize(true);
    mDebug() << "Viewer state was successfully saved to file (" << stateFileName << ")";
}

picojson::value MainWindow::json(bool includingMcInputName) const
{
    picojson::object obj;
    obj.insert(std::make_pair(jkey::VER, global::VERSION_STR));
//    obj.insert(std::make_pair(jkey::CWD, QDir(".").absolutePath().toStdString()));
    if(includingMcInputName) obj.insert(std::make_pair(jkey::CURRENTINP, currentInputFilePath_.toStdString()));
    obj.insert(std::make_pair(gconf::GuiConfig::jkey::GUICONFIG , guiConfig_.jsonValue()));
    for(const auto &tabPair: tabMap_) {
        obj.insert(std::make_pair(jsonKeyFromTabIndex(tabPair.first), tabPair.second->json()));
    }
    return picojson::value(obj);
}

void MainWindow::restoreFromJson(const picojson::value &val)
{
    picojson::object obj = val.get<picojson::object>();
    std::stringstream ss;
    if(obj.empty()) {
        ss << tr("State file is broken or has syntax errors.");
    } else if(obj.find(jkey::VER) == obj.end()) {
        ss << tr("Version string is missing\n (or something in the file is broken.").toStdString();
    } else if(obj.at(jkey::VER).get<std::string>() != global::VERSION_STR) {
        std::stringstream warningss;
        warningss << tr("State-file version is different, application ").toStdString()
                   << "(" << global::VERSION_STR << "), "
                   << tr("state-file ").toStdString()
                   << "(" << obj.at(jkey::VER).get<std::string>() << ")";
        mWarning() << warningss.str();
    }
    auto message = QString::fromStdString(ss.str());
    if(!message.isEmpty()) {
        fileOpenSucceeded_ = false;
        GMessageBox::warning(this, tr("Failed to restore state"), message + tr("\nNothing was done."), false);
        return;
    }

    try {
        // restoreStateフラグとxs読み込みについては、はデフォルトと異なる場合
        // コマンドラインオプションで指定されているので、その場合にはコマンドラインオプション指定を優先させる。
        bool currentRestoreFlag = guiConfig_.restoreState;
        bool currentXsFlag = guiConfig_.cuiConfig.noXs;
        guiConfig_ = gconf::GuiConfig::fromJsonObj(obj.at(gconf::GuiConfig::jkey::GUICONFIG).get<picojson::object>());
        if(currentRestoreFlag != gconf::GuiConfig().restoreState) guiConfig_.restoreState = currentRestoreFlag;
        if(currentXsFlag != gconf::GuiConfig().cuiConfig.noXs) guiConfig_.cuiConfig.noXs = currentXsFlag;
        // restore input file
//        QDir dir(QString::fromStdString(obj.at(jkey::CWD).get<std::string>()));
//        QString fileName = currentInputFilePath_;
//        openFile(QFileInfo(dir, fileName).absoluteFilePath(), false); // 2nd argument should be false to avoid infinte loop.
        // dir情報はjsonに保存しないように変更したので使わない。
        openFile(currentInputFilePath_, false); // 2nd argument should be false to avoid infinte loop.

        //    mDebug() << "Restored guiConfig ===" << guiConfig().toString();
        auto geomTabStateJsonObject = obj.at(jsonKeyFromTabIndex(TABINDEX::GEOMETRY_VIEWER)).get<picojson::object>();
        static_cast<GeometryViewer*>(tabMap_.at(TABINDEX::GEOMETRY_VIEWER))->restoreJson(geomTabStateJsonObject);

        // guiConfigChanged requires simulation class instance. Restore sim instance before emit guiConfigChanged()
        emit guiConfigChanged();
    } catch (std::exception &e) {
        // 今の実装では復元エラーは、状態ファイルに必要なエントリがなく、map.atエラーが起こる。のでwhatは表示しない。
        (void) e;
        GMessageBox::warning(this, tr("Restore failed"), tr("Failed to restore from the state file.\n(The state file may be broken)\nNothing is done."), false);
    }
}

// 第2引数がtrueならinputFile名はrestoreしない。
void MainWindow::restoreFromFile(const QString &stateFileName)
{
    if(!QFile::exists(stateFileName)) {
        mWarning() << "State file (=" << stateFileName << ") not found.";
        return;
    }
    mDebug() << "Restore from file = " << stateFileName;

    try {
        std::ifstream ifs(utils::utf8ToSystemEncoding(stateFileName.toStdString()).c_str());
        picojson::value jval;
        ifs >> jval;
        picojson::object jobj;
        try {
            jobj = jval.get<picojson::object>();
        } catch (...) {
            throw std::runtime_error(tr("State file couldnot be read.").toStdString());
        }

        // stateFileにinputが含まれていればcurrentInputFilePath_を復元する。
        // なければstateFileNameから推定する。
        auto it = jobj.find(MainWindow::jkey::CURRENTINP);
        if (it != jobj.end()) {
            currentInputFilePath_ = QString::fromStdString(it->second.get<std::string>());
        } else {
            currentInputFilePath_ = gutils::inputFileName(stateFileName);
        }
        restoreFromJson(picojson::value(jobj));
        this->setDisabledTabs(false);
    } catch (std::exception &e) {
        std::stringstream ss;
        ss << tr("State restoration failed.\n Reason = ").toStdString() << e.what();
        GMessageBox::warning(this, QString::fromStdString(ss.str()));
    }
}


bool MainWindow::isStateFile(const QString &str)
{
    return gutils::isStateFileName(str);
}


#include <QDebug>
void MainWindow::changeEvent(QEvent *event)
{
//	qDebug() << "changeevent================" << event->type();
//	QMainWindow::changeEvent(event);

    if (Q_NULLPTR == event) return;
	switch(event->type()) {
	case QEvent::LanguageChange:
		// アプリの言語が変更された場合はここ
		this->retranslate();
		break;
	case QEvent::LocaleChange:
		// システムの言語が変更された場合はここに来る。
		{
		QString locale = QLocale::system().name();
		locale.truncate(locale.lastIndexOf('_'));
		loadLanguage(locale);
		}
		break;
	case QEvent::StyleChange:
		// darkスタイルの場合logerのハイライターもダークに変更する
		delete higlighter_;
        higlighter_ = new LogHighlighter(ui->plainTextEditForLog->document(), global::isDarkTheme);
        if(currentTheme_.isEmpty()) setDefaultStyleSheet(true);
		break;
//	case QEvent::WindowStateChange:
//	{
//		QWindowStateChangeEvent* ev = static_cast<QWindowStateChangeEvent*>(event);
//		qDebug() << "state changed! old, new, isminimazed===" << ev->oldState() << this->windowState() << this->isMinimized();
//		if(!this->isMinimized()) {
//			this->hide();
//			this->showMinimized();
//		}
//	}
//		if(this->isMinimized())
//		this->hide();
//		QMainWindow::showMinimized();
		break;
//	case QEvent::FontChange:
//		break;
	default:
		break;
	}
	QMainWindow::changeEvent(event);
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
	if ((event->modifiers() & Qt::ControlModifier) && (event->key() == Qt::Key_PageUp)) {
		int index = ui->tabWidget->currentIndex();
		index = (index < ui->tabWidget->count()-1) ? index+1 : 0;
		ui->tabWidget->setCurrentIndex(index);
		return;
	} else 	if ((event->modifiers() & Qt::ControlModifier) && (event->key() == Qt::Key_PageDown)) {
		int index = ui->tabWidget->currentIndex();
		index = (index > 0) ? index-1 : ui->tabWidget->count()-1;
		ui->tabWidget->setCurrentIndex(index);
		return;
	}
    QMainWindow::keyPressEvent(event);
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    auto mime = event->mimeData();
    if (mime->hasFormat("text/plain") || mime->hasFormat("text/uri-list")) event->acceptProposedAction();
}


void MainWindow::dropEvent(QDropEvent *event)
{
    QString fileName = QUrl(event->mimeData()->text()).path();
    event->acceptProposedAction();
    fileName = fileName.simplified(); // QUrl::path() has CR+LF. so remove by QString::simplified()

    if(!fileName.isEmpty()) {
        closeFile(guiConfig_.restoreState);
        if(isStateFile(fileName)) {
            // 状態復元をドロップした時も自動復元とみなして、状態ファイルからMC入力は復元しない
            restoreFromFile(fileName);
        } else {
            openFile(fileName, guiConfig_.restoreState);
        }
    }
}



void MainWindow::applyFontChangeToWidget()
{
    // NOTE スタイルシートが設定されているとQApplication::setFontの結果が外見に反映されない。
    // https://stackoverflow.com/questions/9308715/setstylesheet-fixates-font-no-longer-updates-for-font-propagation
    // スタイルシートのfont変更伝搬とQAppのfont変更伝搬システムは異なるから反映されないらしい。
    // ということなので強引な解決法として、一旦スタイルシートをクリアしてから再設定している。
    setDefaultStyleSheet(true);  // ここでスタイルシートクリア
    QApplication::setFont(settings::loadUiFont());

    // Propagation of font change by changeEvent(QEvent::FontChange) is unstable.
    // So manualy changing font by QWidget::setFont()
    this->setFont(settings::loadUiFont());
    applyTheme(currentTheme_);
}

void MainWindow::openFile(const QString &fileName, bool loadState)
{
    if(fileName.isEmpty()) return;
    currentInputFilePath_ = QFileInfo(fileName).absoluteFilePath();
    /*
     * NOTE QtのFileDialogでファイルを選択するとパスセパレータは￥ではなく／となる。
     * 入力ファイルに手書きで入力されるファイルパスのセパレータは普通￥なので
     * ここでは￥に統一する。
     * Qtで扱う分にはどちらでも問題ないが、入力ファイル中での区切り文字にどちらが使われているか
     * が問題となる。
     * ↑↓QFileInfoでabsolute化することにしたからもう不要
     */
//    currentInputFilePath_ = currentInputFilePath_.replace(QChar('/'), QChar(PATH_SEP));

    // 前回ファイルと今回ファイルが同じならアクティブタブも前のものに変更する
    if(prevInputFilePath_ == currentInputFilePath_) {
        ui->tabWidget->setCurrentIndex(prevActiveTabIndex_);
    }
    setWindowTitle(QFileInfo(currentInputFilePath_).fileName());
    QString absPath = QFileInfo(currentInputFilePath_).absolutePath();
    // ファイル読み込み後は、ファイルのあるフォルダにカレントディレクトリを変更する。
    // 極力絶対パスを扱っているが一部対応に限界が有る(STLファイル読み込みなど)ため
    QDir::setCurrent(absPath);
    this->readSimulationObjectFromFile();
    ui->action_SaveState->setDisabled(false);
    settings::saveLastOpenedFolderName(QFileInfo(currentInputFilePath_).absoluteDir().path());


    if(loadState) restoreFromFile(gutils::stateFileName(currentInputFilePath_));
    this->setDisabledTabs(false);
}




