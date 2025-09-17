/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef MARKERDIALOG_HPP
#define MARKERDIALOG_HPP

#include <vector>
#include <QDialog>

class MarkerData;

namespace Ui {
class MarkerDialog;
}

class MarkerDialog : public QDialog
{
    Q_OBJECT

public:
    explicit MarkerDialog(const std::vector<MarkerData> &markers, QWidget *parent = nullptr);
    ~MarkerDialog();

    std::vector<MarkerData> getMarkers() const;

private:
    Ui::MarkerDialog *ui;
    void insertLine(const MarkerData &marker);
    bool uncheckAll_;

private slots:
    void addNewLine();
    void cleanAll();
    void removeSelectedRows();
    void checkOrUncheckAll();
    void loadFont();
};

#endif // MARKERDIALOG_HPP
