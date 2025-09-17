/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "texturereader.hpp"

#include <iostream>
#include <QFileInfo>
#include <QObject>
#include <vtkPNGReader.h>
#include <vtkImageReader2.h>
#include "core/io/fileformat.hpp"
#include "core/utils/message.hpp"
#include "core/utils/system_utils.hpp"
#include "core/utils/string_utils.hpp"
#include "gui/io/fileconverter.hpp"

#include <vtkImageData.h>

vtkSmartPointer<vtkTexture> create2DTexture(const QString &filename)
{
    if(!utils::exists(filename.toStdString())) {
        throw std::runtime_error(filename.toStdString() + " was not found");
    }
    auto suffix = QFileInfo(filename).suffix();
    ff::FORMAT2D format;
    if(suffix.isEmpty()) {
        format = ff::FORMAT2D::PNG;
    } else {
        format = ff::strToFormat2D(suffix.toStdString());
    }
    vtkSmartPointer<vtkImageReader2> reader = ff::getVtk2DReader(format);

	// vtkのデフォルトエンコーディングはUTF-8っぽいから変換不要
    reader->SetFileName(filename.toStdString().c_str());
    reader->Update();
    int dims[3] = {1,1,1};
    reader->GetOutput()->GetDimensions(dims);
    if(dims[0] == 1 && dims[1] == 1 && dims[2] == 1) {
        std::stringstream ss;
        ss << QObject::tr("vtk2DReader couldnot read image data. file = ").toStdString() << filename.toStdString() << std::endl;
        throw std::runtime_error(ss.str());
    }

    auto texture = vtkSmartPointer<vtkTexture>::New();
    texture->SetInputConnection(reader->GetOutputPort());
    texture->Update();

    /*
     * テクスチャ読み込み失敗を判定したい
     *
     * 方法１：reader->GetOutputPort()が有効なポインタか?  → ×reader->GetOutputPort()は常に有効なポインタを返す
     * 方法２：texture->GetOutput() 〃　→ ×常に無効なポインタを返す
     * 方法２：texture->GetInput() 〃　→ ×常に有効なポインタを返す
     * 方法３：if(texture) → New()で生成しているんだから常にtrue
     */
//    texture->GetInput()->GetDimensions(dims);
//    if(dims[0] == 1 && dims[1] == 1 && dims[2] == 1) {
//        std::stringstream ss;
//        ss << QObject::tr("Texture creation failed. file = ").toStdString() << filename.toStdString() << std::endl;
//        throw std::runtime_error(ss.str());
//    }
    return texture;
}
