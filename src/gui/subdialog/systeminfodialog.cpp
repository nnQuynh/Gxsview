/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "systeminfodialog.hpp"
#include "ui_systeminfodialog.h"

#include <cstdlib>

#include <QClipboard>
#include <QDebug>
#include <QIcon>
#include <QLocale>
#include <QPixmap>
#include <QProcess>
#include <QString>
#include <QStyle>
#include <QSysInfo>
#include <QTextCodec>

#include "core/utils/message.hpp"
#include "core/utils/system_utils.hpp"
#include "core/utils/system_memutils.hpp"
#include "gui/utils/guiutils.hpp"
#include "gui/guiglobals.hpp"

SystemInfoDialog::SystemInfoDialog(QWidget *parent) :
	QDialog(parent),
	ui(new Ui::SystemInfoDialog)
{
	ui->setupUi(this);
    QString pcore = QString::number(utils::getPhysicalCoreCounts());
    QString lcore = QString::number(utils::getLogicalCoreCounts());
    ui->plainTextEdit->setHidden(true);
    ui->labelAppAndVersion->setText(QString(global::APP_NAME) + " "  + tr("version") + ": " + QString(global::VERSION_STR));
    ui->labelCPU->setText(QSysInfo::currentCpuArchitecture());
    ui->labelCores->setText(pcore + "(" + lcore + ")");
	ui->labelOS->setText(QSysInfo::prettyProductName());
    ui->labelLocale->setText(QLocale::system().name() + "." + QTextCodec::codecForLocale()->name());
	ui->labelMemTotal->setText(QString::number(utils::getTotalMemMB()) + " MB");
    auto usedMemMB = QString::number(utils::getTotalMemMB() - utils::getAvailMemMB());
    ui->labelMemUsed->setText(usedMemMB + "(" + QString::number(utils::getProcessMemMB()) + ") MB");

	auto glinfo = gutils::getOpenGLInfo();
	ui->labelGLVender->setText(QString::fromStdString(glinfo.vendor));
	ui->labelGLRenderer->setText(QString::fromStdString(glinfo.renderer));
	ui->labelGLVersion->setText(QString::fromStdString(glinfo.versionStr));

    auto sz = QFontMetrics(this->font()).height();
	if((glinfo.isMesa && glinfo.version >= 3.0) || (!glinfo.isMesa && glinfo.version >= 2.0)) {
		QIcon icon = style()->standardIcon(QStyle::SP_DialogYesButton);
		ui->labelRequirementIcon->setPixmap(icon.pixmap(QSize(sz, sz)));
		ui->labelRequirementResult->setText("OK");
	} else {
		QIcon icon = style()->standardIcon(QStyle::SP_DialogNoButton);
		ui->labelRequirementIcon->setPixmap(icon.pixmap(QSize(sz, sz)));
		ui->labelRequirementResult->setText("NG: Not valid OpenGL versionr");
	}


    QString binFile = QCoreApplication::applicationFilePath();
    std::vector<std::pair<QString, QStringList>> comAndArgs;
#ifdef __linux__
    comAndArgs.emplace_back(std::make_pair("ldd", QStringList{binFile}));
#elif __APPLE__
    comAndArgs.emplace_back(std::make_pair("otool", QStringList{"-L", binFile}));
#endif

#ifdef QT_DEBUG
    if(!comAndArgs.empty()) {
        QString output("binary file: ");
        output += binFile + "\n";
        if(const char* env_p = std::getenv("LD_LIBRARY_PATH")) {
            output += "\nLD_LIBRARY_PATH = " + QString(env_p) + "\n";
        }
        for(const auto &comPair: comAndArgs) {
            QProcess process;
            process.start(comPair.first, comPair.second);
            process.waitForFinished();
            QString resText(process.readAllStandardOutput());
            output = output + "\n" + comPair.first + ":\n" + resText;
            ui->plainTextEdit->setPlainText(output);
            ui->plainTextEdit->setHidden(false);
        }
    }
#endif
}

SystemInfoDialog::~SystemInfoDialog() {delete ui;}

void SystemInfoDialog::handleCopyToClipboard()
{
    QClipboard *clipboard = QApplication::clipboard();
    std::vector<std::pair<const QLabel*, const QLabel*>> labelAndValues{
        {ui->labelCPU_2, ui->labelCPU},  {ui->labelOS_2, ui->labelOS},
        {ui->labelLocale_2, ui->labelLocale}, {ui->labelMemTotal_2, ui->labelMemTotal},
        {ui->labelGLVendor_2, ui->labelGLVender},
        {ui->labelGLRenderer_2, ui->labelGLRenderer}, {ui->labelGLVersion_2, ui->labelGLVersion}
    };

    QString message = ui->labelAppAndVersion->text() + "\n";
    for(const auto&p: labelAndValues) message += p.first->text() + p.second->text() + "\n";


    clipboard->setText(message);
}
