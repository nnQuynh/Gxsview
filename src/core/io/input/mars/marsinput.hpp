/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef MARSINPUT_HPP
#define MARSINPUT_HPP



#include "core/io/input/mcmode.hpp"
#include "core/io/input/inputdata.hpp"


// MARS: A MULTIPLE-ARRAY SYSTEM USING COMBINATORIAL GEOMETRY (NUREG/CR-0200)
// MARS形式の入力読み取り


namespace inp {

class DataLine;

namespace mars {


class MarsInput : public InputData
{
public:
    MarsInput(const std::shared_ptr<const std::filesystem::path> &absInpPath, const conf::Config &conf)
        :InputData(absInpPath, conf) {config_.mode = McMode::MARS;}
	virtual ~MarsInput(){;}
	// 仮想関数
    void init() override final;
	std::vector<phys::ParticleType> particleTypes() const override final;
};




} // end namespace mars
} // end namespace inp
#endif // MARSINPUT_HPP
