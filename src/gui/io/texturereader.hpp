/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef TEXTUREREADER_HPP
#define TEXTUREREADER_HPP

#include <QString>
#include <vtkSmartPointer.h>

#include <vtkTexture.h>

vtkSmartPointer<vtkTexture> create2DTexture(const QString &filename);


#endif // TEXTUREREADER_HPP
