/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef TRACKCOLORMODIFICATIONDIALOG_HPP
#define TRACKCOLORMODIFICATIONDIALOG_HPP

#include <vector>

#include <QDialog>
#include <QFont>
#include <QWidget>



namespace Ui {
class TrackColorModificationDialog;
}


namespace tjp {

struct ParticleSetting;

class TrackColorModificationDialog : public QDialog
{
    Q_OBJECT

public:
    explicit TrackColorModificationDialog(const ParticleSetting &psettings, QWidget *parent = nullptr);
    ~TrackColorModificationDialog();
   void updateFont(const QFont &uiFont, const QFont &edFont);

   std::pair<double, double> sourceRange() const;
   std::pair<int, int> targetRange() const;
   int colorSource() const;
   int colorTarget() const;

private:
    Ui::TrackColorModificationDialog *ui;
    std::vector<QWidget*> uiWidgets_, edWidgets_;

    // 最初のラベルとsource選択combbox以外のenable/disable
    void setEnabledContents(bool flag);
};


}  // end namespace tjp
#endif // TRACKCOLORMODIFICATIONDIALOG_HPP
