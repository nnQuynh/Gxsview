/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "mainwindow.hpp"

#include <clocale>
#include <cstdlib>
#include <functional>
#include <map>
#include <regex>
#include <string>
#include <unordered_map>


#include <QApplication>
#include <QDateTime>
#include <QDesktopWidget>
#include <QLocale>
#include <QTimer>
#include <QScreen>
#include <QSettings>
#include <QStringList>
#include <QSurfaceFormat>

#include "qvtkopenglwrapperwidget.hpp"
#include <vtkObject.h>

#define DEFINE_GLOBAL_
#include "gui/guiglobals.hpp"
#define DEFINE_GLOBAL_
#include "core/globals.hpp"
// log転送クラスはグローバルオブジェクトにする。のでDEFINE_GLOBAL_が必要。
#define DEFINE_GLOBAL_
#include "core/utils/message.hpp"
#undef DEFINE_GLOBAL_

#include "core/utils/system_utils.hpp"
#include "core/utils/system_memutils.hpp"
#include "core/utils/string_utils.hpp"
#include "core/option/config.hpp"
#include "gui/myapplication.hpp"
#include "gui/option/guioption.hpp"
#include "gui/config/guiconfig.hpp"
#include "gui/subdialog/messagebox.hpp"
#include "gui/settings.hpp"

#ifdef ENABLE_TCP
#include "gui/io/commandexecutor.hpp"
#endif

/*
 * 基本方針
 *
 * 1．QWidgetのメモリ管理は極力コンストラクタ時parent指定の自動管理を利用する。
 *		・QVTK関係ではstd::shared_ptrやQSharedがうまく動作しないことがある。
 *		・std::shared_ptr::getでconnectポインタ破棄時の自動disconnectのタイミングが不定な場合がある
 *		・parent未指定newは極力使用しない
 * 2．QTableViewのようにポインタをセットすると以後そのクラスがdeleteするようになるものもあるので
 *    その場合は仕方ないから生ポインタを使う(そうでないと2重開放になるのでshared_ptr::getを渡してはならない)
 *
 */


// TODO polyhedronを断面カットすると断面が閉じない。多分Polyhedronの陰関数は多分内と外の判定が逆転している
#include <QCommandLineParser>

#include <QMetaType>
#include <QMetaObject>
#include <QString>
#include <QSharedPointer>
Q_DECLARE_METATYPE(QSharedPointer<QString>)
Q_DECLARE_METATYPE(QSharedPointer<std::string>)
Q_DECLARE_METATYPE(std::string)


#include "gui/utils/guiutils.hpp"
/*
 * GUIへのオプションはロングスタイルのみにする。
 * ショートオプションはCUIへ渡す用にする。
 */


#define QUOTE(ARG) QQQ(ARG)
#define QQQ(ARG) #ARG


int main(int argc, char *argv[])
{
    global::mainThreadID = std::this_thread::get_id();
//    std::system((std::string("ldd ") + argv[0]).c_str());
//    abort();
#ifdef DISABLE_VTK_WARNING
    vtkObject::GlobalWarningDisplayOff();
#endif

    qRegisterMetaType<QSharedPointer<QString>>("QSharedPointer<QString>");
    qRegisterMetaType<QSharedPointer<QString>>("QSharedPointer<std::string>");
    qRegisterMetaType<std::string>("std::string");
    qRegisterMetaType<std::unordered_multimap<std::string, std::string>>("std::unordered_multimap<std::string, std::string>");
    qRegisterMetaType<std::pair<std::string, std::string>>("std::pair<std::string, std::string>");  // simulationクラスでファイルオープンに成功したことを伝える。
    qRegisterMetaType<gconf::GuiConfig>("gconf::GuiConfig");
    qRegisterMetaType<gconf::GuiConfig>("GuiConfig");

    MyApplication app (argc, argv);

    QCoreApplication::setOrganizationName(global::ORG_NAME);
    QCoreApplication::setApplicationName(global::APP_NAME);
    QSettings::setDefaultFormat(QSettings::IniFormat);
    std::setlocale(LC_NUMERIC, "C");

    // see https://github.com/Kitware/VTK/blob/master/Examples/GUI/Qt/SimpleView/main.cxx
    QSurfaceFormat::setDefaultFormat(QVTKOpenGLWrapperWidget::defaultFormat());

    // ここから引数とオプションの処理
    QStringList argList = QApplication::arguments();

    /*
     * Option処理は
     * 1．GUIオプションを処理
     * 2．残った引数からCUIオプションを生成
     * という手順。
     */
    QCommandLineParser parser;
    parser.addHelpOption();  	//--help,-hをQCommandLineParserで自動で処理するように依頼
    //オプション以外の純粋な引数についての指定とその説明
    parser.addPositionalArgument("filename", QString("input file (if its suffix is ") + global::STATEFILE_SUFFIX + ", interpreted as a state file).");

    gconf::GuiConfig guiConfig;
    std::vector<GuiOption> optList = GuiOption::createOptionList(&guiConfig);
    for(auto &opt: optList) parser.addOption(opt.qOption());
    //parse()がfalseを返す場合、未定義のオプションが設定されているのでエラー
    if(!parser.parse(argList)){
        QString error_str("illegal option --");
        for(auto &errName: parser.unknownOptionNames()) error_str.append("\"" + errName + "\"");
        try {
            mFatal{error_str};
        } catch (...) {
            std::exit(EXIT_FAILURE);
        }
    } else {
        parser.process(argList);
    }
    // オプションの実行。同じオプションが複数あった場合は先に出てくる値の方が有効となる(今の実装では)。
    // オプションを実行すると(1)オプションに応じたargListの加工、(2)グローバル変数への反映の何れかが行われる。
    try {
        for(auto &opt: optList) if(parser.isSet(opt.qOption())) opt.proc(parser, &argList);
    } catch (std::exception &e) {
        mFatal(std::string("Option processing failed reason = ") + e.what());
    }

    // guiオプションの作成。今の所コマンドラインオプションから永続的に設定されるGUI独自の項目はないのでここでguiConfigを生成して良い。
    std::vector<std::string> argStrList;
    for(auto &qstr: argList) argStrList.push_back(qstr.toStdString());
//    mDebug() << guiConfig.toString();
    mDebug() << "config:\n" << guiConfig.cuiConfig.toString();

	guiConfig.cuiConfig.procOptions(&argStrList);
    // オプションの中にはmainWindowのslotにシグナル接続するものがあるので
    // オプション処理の前にmainWindowのインスタンスを作る
    MainWindow *mainWindow = new MainWindow(Q_NULLPTR);

    // argListの方からはオプション文字列は削除されていないことに注意。
    mainWindow->setGuiConfig(guiConfig);
    QApplication::setFont(settings::defaults::uiFont());
    if(argStrList.size() == 1) argStrList.push_back("");  // ダミーの初期inputファイル名として空の文字列を追加
    assert(argStrList.size() == 2); // ここでargStrListはプログラム名と引数の2個になっているはず。
    QString inputFileName = QString::fromStdString(argStrList.at(1));
    if(guiConfig.clearStateFile) { // ここでstateファイルを削除する
        QFile::remove(gutils::stateFileName(inputFileName));
    }

    mainWindow->init(inputFileName);  // mainwindowには正味の引数のみ(現時点ではプログラム名とphits入力ファイル名のみ。)
	QRect rec = QGuiApplication::screens().at(0)->geometry();
	// TOOD ここは前回のサイズを使ったほうがいいかもしれない
	mainWindow->resize(static_cast<int>(rec.width()*0.8),  static_cast<int>(rec.height()*0.8));

#ifdef ENABLE_TCP
	std::unique_ptr<CommandExecutor> commander;
	if(guiConfig.port > 0 || guiConfig.cuiConfig.quiet) {
        // TCP接続するときはQVTKWidget等がRender時にfocusされないようにしている
        mainWindow->setAttribute(Qt::WA_ShowWithoutActivating);
        mainWindow->setWindowState(Qt::WindowMinimized);
		mainWindow->setFocusPolicy(Qt::NoFocus);
		commander = std::make_unique<CommandExecutor>(nullptr, guiConfig.port, guiConfig.allowedHosts, mainWindow);
        commander->startTcpServer();

		 // Windowsではバグ(多分)でshowMinimizedをいきなり呼ぶと最小化されない。
		// 但しprogress関係のwidget等も（バグで？）active化を避けられないのでminimized動作はあきらめた方がよいかもしれない
#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
		mainWindow->showNormal();
#endif
		mainWindow->showMinimized();

	} else {
		mainWindow->show();
	}
#else
    mainWindow->show();
#endif

    QObject::connect(mainWindow, SIGNAL(requestChangeStyleSheet(QString)),
                     mainWindow, SLOT(setGlobalStyleSheet(QString)));
    // Theme should be applied in the eventLoop. So QTime is used.
    if(!guiConfig.cssName.isEmpty()) QTimer::singleShot(0, [=](){mainWindow->applyTheme(guiConfig.cssName);});
    if(!guiConfig.langName.isEmpty())QTimer::singleShot(100, [=](){mainWindow->loadLanguage(guiConfig.langName);});
	app.setMainWindow(mainWindow);


    return app.exec();
}

#undef QQQ
#undef QUOTE
