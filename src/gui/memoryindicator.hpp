/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef MEMORYINDICATOR_HPP
#define MEMORYINDICATOR_HPP


#include <QThread>
#include <QTimer>
#include <QWidget>

class MemDetector: public QObject
{
    Q_OBJECT
public:
    MemDetector();
public slots:
    void handleRequestMemStat();
signals:
    void sendMems(long, long);
};



namespace Ui {
class MemoryIndicator;
}

class MemoryIndicator : public QWidget
{
    Q_OBJECT

public:
    explicit MemoryIndicator(const long totMem);
    ~MemoryIndicator();
    void startMonitor();
    void resizeEvent(QResizeEvent* event) override final;
public slots:
    void handleFontChanged();
signals:
    void requestMemStat();

private:
    Ui::MemoryIndicator *ui;
    QTimer timer_;
    const unsigned long totalMemMB_;
    bool isReady_;
    QThread workerThread_;
    MemDetector *detector_;

private slots:
    void updateStatus(long availMemMB, long procMemMB);
};

#endif // MEMORYINDICATOR_HPP
