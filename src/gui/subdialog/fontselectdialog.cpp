/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "fontselectdialog.hpp"
#include "ui_fontselectdialog.h"

#include "core/utils/message.hpp"
#include "gui/settings.hpp"
#include "gui/utils/guiutils.hpp"

FontSelectDialog::FontSelectDialog(QWidget *parent) :
    QDialog(parent),ui(new Ui::FontSelectDialog),
    uiFont_(settings::loadUiFont()), editorFont_(settings::loadEditorFont())
{
    ui->setupUi(this);
    this->setWindowTitle(tr("Select fonts"));
    updateButtonLabels();
}

FontSelectDialog::~FontSelectDialog() {delete ui;}

void FontSelectDialog::updateButtonLabels()
{
    ui->pushButtonUiFont->setText(gutils::simpleFontString(uiFont_.toString()));
    ui->pushButtonEditorFont->setText(gutils::simpleFontString(editorFont_.toString()));
    ui->pushButtonUiFont->setFont(uiFont_);
    ui->pushButtonEditorFont->setFont(editorFont_);
}

void FontSelectDialog::selectUiFont()
{
    gutils::chooseAndSetFont(this, &uiFont_, ui->pushButtonUiFont);
    updateButtonLabels();
}

void FontSelectDialog::selectEditorFont()
{
    gutils::chooseAndSetFont(this, &editorFont_, ui->pushButtonEditorFont);
    updateButtonLabels();
}

void FontSelectDialog::loadDefaultFonts()
{
    uiFont_ = settings::defaults::uiFont();
    editorFont_ = settings::defaults::editorFont();
    updateButtonLabels();
}
