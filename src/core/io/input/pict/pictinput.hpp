/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef PICTINPUT_HPP
#define PICTINPUT_HPP

#include <list>
#include <tuple>
#include <vector>

#ifdef ENABLE_GUI
#include <QObject>
#endif

#include "core/physics/physconstants.hpp"
#include "core/io/input/mcmode.hpp"
#include "core/io/input/inputdata.hpp"
#include "core/io/input/pict/csta.hpp"


namespace inp {
namespace pict{




class PictInput : public InputData
{
#ifdef ENABLE_GUI
    Q_OBJECT
#endif
public:
    PictInput(const std::shared_ptr<const std::filesystem::path> &absInpPath, const conf::Config &conf);
    virtual ~PictInput(){}

    void init() override final;
    std::vector<phys::ParticleType> particleTypes() const override final;

private:
    inp::pict::FORMAT format_;
    inp::pict::TYPE type_;
    bool isTimeDependent_;

//    std::tuple<std::line<DataLine>, std::line<DataLine> ,std::line<DataLine>>
//        createGSTAGeometry(inp::pict::GEOM geom, std::line<DataLine> *datalines);
    void createSphericalGeometry();
    void createCylinderGeometry();
    void createSlabGeometry();
};

}  // end namespace pict
}  // end namespace inp
#endif // PICTINPUT_HPP
