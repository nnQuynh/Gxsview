/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef FONTSELECTDIALOG_HPP
#define FONTSELECTDIALOG_HPP

#include <vector>
#include <QDialog>
#include <QFont>
#include <QString>
namespace Ui {
class FontSelectDialog;
}

class FontSelectDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FontSelectDialog(QWidget *parent = nullptr);
    ~FontSelectDialog();

    QFont getUiFont() const {return uiFont_;}
    QFont getEditorFont() const {return editorFont_;}
private:
    Ui::FontSelectDialog *ui;
    QFont uiFont_;
    QFont editorFont_;

    void updateButtonLabels();

private slots:
    void selectUiFont();
    void selectEditorFont();
    void loadDefaultFonts();
};

#endif // FONTSELECTDIALOG_HPP
