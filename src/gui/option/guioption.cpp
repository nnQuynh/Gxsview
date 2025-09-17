/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "guioption.hpp"

#include <cstdlib>
#include <iostream>

#include <QDir>
#include <QFile>
#include <QString>
#include <QTextStream>

#include "core/utils/message.hpp"
#include "core/utils/system_utils.hpp"
#include "gui/settings.hpp"
#include "gui/guiglobals.hpp"
#include "gui/mainwindow.hpp"
#include "gui/config/guiconfig.hpp"


// 引数リストを格納したstrListからオプションの部分を削除する関数
void RemoveOptStrings(const QStringList &optNames, QStringList *strList) {
	int index = 0;
	for(auto &optName: optNames) {
		while(index = strList->indexOf(QRegExp("--" + optName + "=.*")), index != -1) {
			strList->removeAt(index);
		}
	}
	// --option=val型のオプション文字列を削除した後に --option型の削除をする。
	for(auto &optName: optNames) {
		while(index = strList->indexOf(QRegExp("--" + optName + "$")), index != -1) {
			strList->removeAt(index);
		}
	}
}


GuiOption::GuiOption(const QCommandLineOption &qop, const GuiOption::ProcFuncType &func)
	:qOption_(qop), procFunc_(func)
{;}


const std::vector<GuiOption> &GuiOption::createOptionList(gconf::GuiConfig *guiConfig)
{
	using ComOpt = QCommandLineOption;


	// オプションの情報設定
	// --css
	QDir cssDir("://css");
	QString themeNames;
	for(auto &themeName: cssDir.entryList()) {  // themeはリソースファイルをスキャンして追加
		themeNames += "|" + themeName;
	}
	themeNames = themeNames.mid(1);
	ComOpt cssOpt(QStringList() << "css",                //オプション文字列
				  "Apply style sheet", //help表示の際のオプション説明
				  themeNames,       //オプション指定例
                  "");  // デフォルト値
    // argList: arguments for gxsview.core
    auto cssFunc = [cssOpt, guiConfig](const QCommandLineParser &parser, QStringList *argList){
        RemoveOptStrings(cssOpt.names(), argList);
        guiConfig->cssName = parser.value(cssOpt);
    };



	// --verbose
	ComOpt verboseOpt(QStringList{"verbose"}, "Set verbose flag on", "", "not set");
	auto verboseFunc = [verboseOpt](const QCommandLineParser &parser, QStringList *argList) {
		(void)parser;
		RemoveOptStrings(verboseOpt.names(), argList);
		// ここにveboseオプション処理
		// coreの方に-vとして渡す
		argList->append("-v");
	};

	// --threads
	ComOpt threadOpt(QStringList{"threads"}, "Number of threads. positive:number of threads, negative or 0: auto", "integer", "1");
	auto threadFunc = [threadOpt](const QCommandLineParser &parser, QStringList *argList){
		RemoveOptStrings(threadOpt.names(), argList);
		bool ok = false;
		int val = parser.value(threadOpt).toInt(&ok);
		if(ok) {
			val = utils::guessNumThreads(val);
		} else {
			mWarning() << "--thread=" << val << "is not a legal option, num thread=1 was applied.";
			val = 1;
		}
		argList->append(QString::fromStdString(std::string("-t=") + std::to_string(val)));
	};

    // --mode
    ComOpt modeOpt(QStringList{"mode"}, "Select the target MC code. \"mcnp\", \"phits\", \"auto\", and so on are acceptable.", "auto");
    auto modeFunc = [modeOpt](const QCommandLineParser &parser, QStringList *argList){
        RemoveOptStrings(modeOpt.names(), argList);
        std::string modeStr = parser.value(modeOpt).toStdString();
        auto mode = inp::stringToMcMode(modeStr);
        argList->append(QString::fromStdString(std::string("-m=") + inp::getModeString(mode)));
    };

//    // --draw-immediately
//    ComOpt drawImmediatelyOpt(QStringList{"draw-immediately"}, "Draw after reading files immediately", "", "not set");
//    auto drawImmediatelyFunc = [drawImmediatelyOpt, guiConfig](const QCommandLineParser &parser, QStringList *argList) {
//        (void)parser;
//        RemoveOptStrings(drawImmediatelyOpt.names(), argList);
//        guiConfig->drawImmediately = true;
//    };
//    // --save
//    ComOpt saveOpt(QStringList{"save"}, "Save state when application is closed", "", "not set");
//    auto saveFunc = [saveOpt, guiConfig](const QCommandLineParser &parser, QStringList *argList) {
//        (void)parser;
//        RemoveOptStrings(saveOpt.names(), argList);
//        guiConfig->autoSaveState = true;
//    };
    // --disable-restore
    ComOpt restoreOpt(QStringList{"disable-restore"}, "Disable auto save/restoration from the previous session state", "", "true");
    auto restoreFunc = [restoreOpt, guiConfig](const QCommandLineParser &parser, QStringList *argList) {
        (void)parser;
        RemoveOptStrings(restoreOpt.names(), argList);
        guiConfig->restoreState = false;
    };
    // --enable-restore
    ComOpt enableRestoreOpt(QStringList{"enable-restore"}, "Enable auto save/restoration from the previous session state", "", "not set");
    auto enableRestoreFunc = [enableRestoreOpt, guiConfig](const QCommandLineParser &parser, QStringList *argList) {
        (void)parser;
        RemoveOptStrings(enableRestoreOpt.names(), argList);
        guiConfig->restoreState = true;
    };

    // --clear-state
    ComOpt clearStateOpt(QStringList{"clear-state"}, "Remove auto-saved state file at startup.", "", "not set");
    auto clearStateFunc = [clearStateOpt, guiConfig](const QCommandLineParser &parser, QStringList *argList) {
        (void)parser;
        RemoveOptStrings(clearStateOpt.names(), argList);
        guiConfig->clearStateFile = true;
    };

    // --clean
    ComOpt verOpt(QStringList{"version"}, "Show version and exit.", "", "");
    auto verFunc = [verOpt, guiConfig](const QCommandLineParser &parser, QStringList *argList) {
        (void)parser;
        RemoveOptStrings(verOpt.names(), argList);
        std::cout << global::APP_NAME << " version " << global::VERSION_STR << std::endl;
        std::exit(EXIT_SUCCESS);
    };

    // --clean
    ComOpt cleanOpt(QStringList{"clean"}, "Clear any cached information (state file, last opened dir etc.).", "", "not set");
    auto cleanFunc = [cleanOpt, guiConfig](const QCommandLineParser &parser, QStringList *argList) {
        (void)parser;
        RemoveOptStrings(cleanOpt.names(), argList);
        guiConfig->clearStateFile = true;
        settings::clearSettings();
    };
    // --quiet
    ComOpt quietOpt(QStringList{"quiet"}, "Supress output messages.", "", "not set");
    auto quietFunc = [quietOpt, guiConfig](const QCommandLineParser &parser, QStringList *argList) {
        (void)parser;
        RemoveOptStrings(quietOpt.names(), argList);
        guiConfig->cuiConfig.quiet = true;
    };

    // --color-by-density=
    ComOpt colorByDensOpt(QStringList{"color-by-density"}, "Change cell color by its density [-1,1]. Within this ratio, val or sat is modified", "float", "not set");
    auto colorByDensFunc = [colorByDensOpt](const QCommandLineParser &parser, QStringList *argList) {
        RemoveOptStrings(colorByDensOpt.names(), argList);
        // This is one of the core functions, passing core code as "-color-by-density"
        argList->append("-color-by-density=" + parser.value(colorByDensOpt));
    };
    // --disable-log
    // このオプションはGUI時のログをコントロールするオプションなのでcoreには与えない
    ComOpt disableLogOpt(QStringList{"disable-log"}, "Disable output to a default log file", "", "se");
    auto disableLogFunc = [disableLogOpt](const QCommandLineParser &parser, QStringList *argList) {
        Q_UNUSED(parser);
        RemoveOptStrings(disableLogOpt.names(), argList);
        global::logFwd.disableLogFile();
    };
    // --enable-log
    ComOpt enableLogOpt(QStringList{"enable-log"}, "Enable output to a default log file", "", "not set");
    auto enableLogFunc = [enableLogOpt](const QCommandLineParser &parser, QStringList *argList) {
        Q_UNUSED(parser);
        RemoveOptStrings(enableLogOpt.names(), argList);
        global::logFwd.enableLogFile(std::string(global::APP_NAME) + ".log");
    };
    // --color=
    ComOpt colorOpt(QStringList{"color"}, "Apply user defined palette file", "string", "empty");
    auto colorOptFunc = [colorOpt](const QCommandLineParser &parser, QStringList *argList) {
        RemoveOptStrings(colorOpt.names(), argList);
        argList->append("-color="+parser.value(colorOpt));
    };

    // --config-file=
    ComOpt confFileOpt(QStringList{"config-file"}, "Apply config file", "string", "empty");
    auto confFileOptFunc = [confFileOpt, guiConfig](const QCommandLineParser &parser, QStringList *argList) {
        RemoveOptStrings(confFileOpt.names(), argList);
        *guiConfig = gconf::GuiConfig::fromJsonFile(parser.value(confFileOpt).toStdString());
    };
    // --lang=
    ComOpt langOpt(QStringList{"lang"}, "Initial language", "string", "\"en\"");
    auto langOptFunc = [langOpt, guiConfig](const QCommandLineParser &parser, QStringList *argList) {
        RemoveOptStrings(langOpt.names(), argList);
        guiConfig->langName = parser.value(langOpt);
    };


#ifndef DISABLE_TAB_XSVIEW
	// --no-xs
    ComOpt noXsOpt(QStringList{"no-xs"}, "Do not read xs files.", "", "set");
	auto noXsFunc = [noXsOpt](const QCommandLineParser &parser, QStringList *argList) {
		(void)parser;
		RemoveOptStrings(noXsOpt.names(), argList);
		// core機能なのでcoreの方に-no-xsとして渡す
		argList->append("-no-xs");
    };
    // --xs
    ComOpt xsOpt(QStringList{"xs"}, "Read xs files.", "", "not set");
    auto xsFunc = [xsOpt](const QCommandLineParser &parser, QStringList *argList) {
        (void)parser;
        RemoveOptStrings(xsOpt.names(), argList);
        // core機能なのでcoreの方に-no-xsとして渡す
        argList->append("-xs");
    };
	// --xsdir=
	ComOpt xsdirOpt(QStringList{"xsdir"}, "XSDIR file path.", "string", "empty");
	auto xsdirFunc = [xsdirOpt](const QCommandLineParser &parser, QStringList *argList){
		RemoveOptStrings(xsdirOpt.names(), argList);
		argList->append("-xsdir="+parser.value(xsdirOpt));
	};
#endif

#ifdef ENABLE_TCP
    // --port=
    ComOpt portOpt(QStringList{"port"}, "TCP port", "integer", "empty");
    auto portFunc = [portOpt, guiConfig](const QCommandLineParser &parser, QStringList *argList){
        RemoveOptStrings(portOpt.names(), argList);
        guiConfig->port = parser.value(portOpt).toInt();
    };
    // --allow=
    ComOpt allowOpt(QStringList{"allow"}, "Allowed remote hosts(separate by comma if necessary)", "string", "empty");
    auto allowFunc = [allowOpt, guiConfig](const QCommandLineParser &parser, QStringList *argList){
        RemoveOptStrings(allowOpt.names(), argList);
        guiConfig->allowedHosts  = parser.value(allowOpt).split(QChar(','), Qt::SkipEmptyParts);
    };
#endif

//	// --integer-name
//	ComOpt intNameOpt(QStringList{"integer-name"}, "Treat cell and surface names as integers.", "", "not set");
//	auto intNameFunc = [intNameOpt](const QCommandLineParser &parser, QStringList *argList) {
//		(void)parser;
//		RemoveOptStrings(intNameOpt.names(), argList);
//		// core機能なのでcoreの方に-integer-nameとして渡す
//		argList->append("-integer-name");
//	};



	static const std::vector<GuiOption> optionList{
		{GuiOption(cssOpt, cssFunc)},
		{GuiOption(verboseOpt, verboseFunc)},
        {GuiOption(restoreOpt, restoreFunc)},
        {GuiOption(enableRestoreOpt, enableRestoreFunc)},
        {GuiOption(clearStateOpt, clearStateFunc)},
        {GuiOption(verOpt, verFunc)},
        {GuiOption(cleanOpt, cleanFunc)},
		{GuiOption(threadOpt, threadFunc)},
        {GuiOption(modeOpt, modeFunc)},
        {GuiOption(colorByDensOpt, colorByDensFunc)},
		{GuiOption(disableLogOpt, disableLogFunc)},
		{GuiOption(enableLogOpt, enableLogFunc)},
		{GuiOption(colorOpt, colorOptFunc)},
		{GuiOption(confFileOpt, confFileOptFunc)},
        {GuiOption(langOpt, langOptFunc)},
        {GuiOption(quietOpt, quietFunc)},
#ifndef DISABLE_TAB_XSVIEW
        {GuiOption(noXsOpt, noXsFunc)},
        {GuiOption(xsOpt, xsFunc)},
        {GuiOption(xsdirOpt, xsdirFunc)},
#endif
#ifdef ENABLE_TCP
        {GuiOption(portOpt, portFunc)},
        {GuiOption(allowOpt, allowFunc)},
#endif
	};


	return optionList;
}
