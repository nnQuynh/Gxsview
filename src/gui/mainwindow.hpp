/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef MAINWINDOW_HPP
#define MAINWINDOW_HPP

#include <functional>
#include <unordered_map>

#include <QFileInfo>
#include <QMainWindow>
#include <QString>
#include <QStringList>
#include <QTranslator>


#include "component/picojson/picojson.h"
#include "gui/config/guiconfig.hpp"
#include "gui/loghighlighter.hpp"
#include "gui/simulationobject.hpp"
#include "gui/tabitem.hpp"
#include "gui/verticaltabwidget.hpp"

#include "gui/io/commandclass.hpp"

class GeometryViewer;

namespace Ui {
class MainWindow;
}

enum TABINDEX: int {
    GEOMETRY_VIEWER = 0,
    SECTIONAL_VIEWER = 1,
    XS_VIEWER = 2,
    INPUT_VIEWER = 3
};

class MainWindow : public QMainWindow
{
    friend class MyApplication;
	Q_OBJECT
#ifdef ENABLE_TCP
    friend class CommandExecutor;
#endif

public:
    struct jkey{
      static constexpr char VER[] = "version";
      static constexpr char CWD[] = "cwd";
      static constexpr char CURRENTINP[] = "currentInp";
    };
	explicit MainWindow(QWidget *parent = 0);
	void init(const QString &initialFileName);
	//explicit MainWindow(QWidget *parent, QStringList argList);
	~MainWindow();
    void setGuiConfig(const gconf::GuiConfig &guiConf) {guiConfig_ = guiConf;}
    gconf::GuiConfig guiConfig() const {return guiConfig_;}
    void emitGuiConfigChanged();

signals:
	void requestChangeStyleSheet(const QString &str);
	void inputFilesChanged(std::unordered_multimap<std::string, std::string> inpMap);
    void requestUpdateGeometryViewer(bool doNotChangeRegion);
	// mainWindowのguiConfig_メンバが変更された時に発信される。
    // GUIパーツはポインタを共有しているのでデータ自体はemitで送る必要はない。
	void guiConfigChanged();
    void guiColorConfigChanged();
    void fontChanged();

protected:
    void closeEvent(QCloseEvent *event) override final;
	void changeEvent(QEvent*event) override final;
    void keyPressEvent(QKeyEvent *event) override final;
    void dragEnterEvent(QDragEnterEvent *event) override final;
    void dropEvent(QDropEvent *event) override final;


private:
	Ui::MainWindow *ui;
    bool fileOpenSucceeded_;
	SimulationObject simulationObj_;
    QString currentInputFilePath_;  // inputファイル(絶対パス)
    QString currentTheme_;
	std::unordered_map<int, TabItem*> tabMap_;
	LogHighlighter *higlighter_;
	QString currentLanguage_;
	QTranslator translator_;
    gconf::GuiConfig guiConfig_;
    // 前回のデータ
    int prevActiveTabIndex_;
    QString prevInputFilePath_;



    void applyFontChangeToWidget();
    void openFile(const QString &fileName, bool loadState);
	void retranslate();
    void setDisabledTabs(bool flag);
    // Font
    void setBiggerFont();
    void setSmallerFont();
    // defaultのスタイルシートに戻す。引数がtrueならcssをクリアする。
    void setDefaultStyleSheet(bool flag);
    // save/load state
    void removeStateFile() const;
    void saveState(const QString &stateFileName, bool includingMcInputName) const;
    picojson::value json(bool includingMcInputName) const;
    void restoreFromJson(const picojson::value &val);
    void restoreFromFile(const QString &stateFileName);

    static bool isStateFile(const QString &str);


public slots:
    void readSimulationObjectFromFile();
	void showStatusMessage(QString str);
	void printLog(QSharedPointer<std::string> strP);
	void applyTheme(const QString &themeName);
    void loadLanguage(QString languageName);  	// 言語名(ja, en等)を指定して翻訳をロード

private slots:
    void closeFile(bool doSaveState);
    void reloadRootFile();
    void openFileWithDialog();
	void showLicense();
	void showSystemInfo();
	void updateGlobalNumThreads(int num);
    void setGlobalStyleSheet(QString css);
	void exportTabToRaster();
	void exportTabToVector();

};

#endif // MAINWINDOW_HPP
