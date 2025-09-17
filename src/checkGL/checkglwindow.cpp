/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "checkglwindow.hpp"
#include "ui_checkglwindow.h"

#include <vector>
#include <QApplication>
#include <QClipboard>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QRegExp>
#include <QStringList>
#include <QTextCodec>

#include "gui/utils/guiutils.hpp"
#include "core/utils/message.hpp"
#include "core/utils/system_utils.hpp"
#include "core/utils/system_memutils.hpp"
#include "checkGL/checkgllicensedialog.hpp"

namespace {
constexpr char ENGLISH_LOCALE_NAME[] = "en";
constexpr int GL_WIDGET_WIDTH = 300;
constexpr int GL_WIDGET_HEIGHT = 200;
constexpr int TIMER_MSEC = 10;

constexpr double MESA_REQUIRED_VERSION = 3.1;
constexpr double OPENGL_REQUIRED_VERSION = 2.0;

// return "japanese"  when argument is "ja"
QString langNameToLongName(const QString &langName)
{
    return QLocale::languageToString(QLocale(langName).language());
}

// lang filename to lang name.
QString langFilenameToLangName(const QString &langFileName)
{
    static QRegExp rx("checkGL_(..)\\.qm");
    rx.indexIn((langFileName));
    return rx.cap(1);
}

QString langNameToLangFilename(const QString &langName)
{
    return "checkGL_" + langName + ".qm";
}
}  // end anonymous namespace




// langNameは２文字の言語名 "jp"
void MainWindow::loadLanguage(const QString &languageName)
{
    currentLanguageName_ = languageName;
    mDebug() << "Load language ===" << currentLanguageName_;
    QString languageFileName = langNameToLangFilename(currentLanguageName_);
    if(currentLanguageName_ == ENGLISH_LOCALE_NAME || !QFile::exists(languageFileName)) {
        if(!QFile::exists(languageFileName)) mWarning() << "No language file found =" << languageFileName << ", no translation applied.";
        translator_.load("");
        qApp->removeTranslator(&translator_);
    } else {
        translator_.load(languageFileName);
        qApp->removeTranslator(&translator_);
        QLocale locale(langFilenameToLangName(languageFileName));
        QLocale::setDefault(locale);
        qApp->installTranslator(&translator_);
    }

    ui->retranslateUi(this);
    initSystemInfo();
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow), openGLWidget_(new CustomOpenGLWidget(this))
{
    ui->setupUi(this);
    openGLWidget_->setHidden(true);
    this->setWindowTitle("checkGL");
    initSystemInfo();

    connect(ui->action_License, &QAction::triggered, this, &MainWindow::showLicense);
    connect(this, &MainWindow::openGLOK, this, &MainWindow::displayOK);

    // デフォルトの英語メニュー登録
    auto langActionEn = new QAction("English", this);
    connect(langActionEn, &QAction::triggered, [=](){loadLanguage("en");});
    ui->menu_Language->addAction(langActionEn);

    // langフォルダ以下をスキャンして翻訳ファイルリストを取得
    QDir currentDir(QCoreApplication::applicationDirPath());
//    qDebug() << "currentDir ===" << currentDir.absolutePath();
    QStringList nameFilters;
    nameFilters.append("checkGL*.qm");
    QStringList qmList = currentDir.entryList(nameFilters, QDir::Files);

    // QLocaleのコンストラクタ引数は２文字の言語名  "jp"
    // QLocale::languageToString(QLocale::language())は普通の名前 "japanese"
    for(auto &langFileName: qmList) {
        QString langName = langFilenameToLangName(langFileName);
        if(langName.isEmpty()) continue;
        auto langAction = new QAction(langNameToLongName(langName), this);
        connect(langAction, &QAction::triggered, [=](){loadLanguage(langName);});
        ui->menu_Language->addAction(langAction);
    }

//    // 初期言語ロード
    QString systemLocaleName = QLocale::system().name();		// "ja_JP"
    systemLocaleName.truncate(systemLocaleName.lastIndexOf('_')); // "ja"
    loadLanguage(systemLocaleName);

}

MainWindow::~MainWindow() {delete ui;}

void MainWindow::changeEvent(QEvent *ev)
{
    if(ev->type() == QEvent::LanguageChange) {
//        mDebug() << "Language Changed!!!!!!!!!1 lang=" << currentLanguageName_;
        messageCatalogue_.updateMessages(currentLanguageName_);
    }
    this->openGLWidget_->setHidden(true);
    QMainWindow::changeEvent(ev);
}

void MainWindow::initSystemInfo()
{
    ui->labelCPU->setText(QSysInfo::currentCpuArchitecture());
    ui->labelOS->setText(QSysInfo::prettyProductName());
    ui->labelLocale->setText(QLocale::system().name() + "." + QTextCodec::codecForLocale()->name());
    ui->labelMemory->setText(QString::number(utils::getTotalMemMB()) + " (" + QString::number(utils::getAvailMemMB()) + ") MB");
}

void MainWindow::checkGL()
{
    ui->openGLWidget->show();
    gutils::OpenGLInfo glinfo = gutils::getOpenGLInfo();
    ui->labelGLVendor->setText(QString::fromStdString(glinfo.vendor));
    ui->labelGLRenderer->setText(QString::fromStdString(glinfo.renderer));
    ui->labelGLVersion->setText(QString::fromStdString(glinfo.versionStr));

    if(glinfo.vendor.empty()) {
        mDebug() << "No OpenGL vendor found";
        ui->labelDiagnosis->setText(messageCatalogue_.getMessage(currentLanguageName_, OGL::OPENGL_NOT_FOUND));
    } else if(glinfo.isMesa && glinfo.version < MESA_REQUIRED_VERSION) {
        ui->labelDiagnosis->setText(messageCatalogue_.getMessage(currentLanguageName_, OGL::INVALID_VERSION_MESA));
    } else if(glinfo.version < OPENGL_REQUIRED_VERSION) {
        ui->labelDiagnosis->setText(messageCatalogue_.getMessage(currentLanguageName_, OGL::INVALID_VERSION));
    } else {
        ui->labelDiagnosis->setText(messageCatalogue_.getMessage(currentLanguageName_, OGL::OK));
        emit openGLOK();
    }
}


void MainWindow::copyToClipboard()
{
    QClipboard *clipboard = QApplication::clipboard();
    std::vector<std::pair<const QLabel*, const QLabel*>> labels{
        {ui->labelCPU_2, ui->labelCPU},
        {ui->labelOS_2, ui->labelOS},
        {ui->labelLocale_2, ui->labelLocale},
        {ui->labelMemory_2, ui->labelMemory},
        {ui->labelGLVendor_2, ui->labelGLVendor},
        {ui->labelGLRenderer_2, ui->labelGLRenderer},
        {ui->labelGLVersion_2, ui->labelGLVersion},
    };
    QString message;
    for(const auto& lbp: labels) {
        message += lbp.first->text() + " " + lbp.second->text() + "\n";
    }
    message += "Diagnosis: " + ui->labelDiagnosis->text();
    clipboard->setText(message);
}

void MainWindow::showLicense() {LicenseDialog(this).exec();}



// qopenglwidgetにOKサインを表示すると格好が良い
void MainWindow::displayOK()
{
    delete openGLWidget_;
    openGLWidget_ = new CustomOpenGLWidget(this);
    openGLWidget_->setMinimumHeight(GL_WIDGET_HEIGHT);
    openGLWidget_->setMinimumWidth(GL_WIDGET_WIDTH);
    openGLWidget_->show();
    openGLWidget_->startTimer(TIMER_MSEC);
    ui->groupBoxDiagnosis->layout()->addWidget(openGLWidget_);
}
