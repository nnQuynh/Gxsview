/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef FILECONVERTER_HPP
#define FILECONVERTER_HPP

#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include <QFileInfo>



#include "core/io/fileformat.hpp"

#include <vtkSmartPointer.h>
#include <vtkImageWriter.h>
#include <vtkImageReader2.h>

namespace img {
struct Color;
}

class vtkPolyData;
class vtkRenderWindow;

namespace ff {


void exportFile(FORMAT3D format, const std::string &fileBaseName, vtkPolyData *polyData,
                const std::shared_ptr<const img::Color>& color, double factor, bool reverse = false);

// QFileDialog::getSaveFileName を使ってファイル名とフォーマットを取得する。
std::pair<QFileInfo, ff::FORMAT2D> getFileAndFormat2D(std::vector<ff::FORMAT2D> excludingFormats =std::vector<ff::FORMAT2D>());

// formatから適当にwriterを作成して返す。
vtkSmartPointer<vtkImageWriter> getVtk2DWriter(ff::FORMAT2D format);
vtkSmartPointer<vtkImageReader2> getVtk2DReader(ff::FORMAT2D format);

void exportRenderWindowToRasterGraphics(vtkRenderWindow *rwindow);
// 注意！ RenderWindowの操作を伴うのでサブスレッド実行は不可
void exportFile2D(FORMAT2D format, const std::string &fileName, vtkRenderWindow *rwindow);

}
#endif // FILEFORMAT_HPP
