/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "matrix_utils.hpp"

#include "string_utils.hpp"
#include "message.hpp"
#include "core/formula/fortran/fortnode.hpp"


namespace {
const int NUM_ORTHORELAX_LOOP = 50;
// 回転行列が直交行列でない場合はグラム・シュミット直交化で直交行列化する。
void orthogonalize(math::Matrix<3> *rotMat)
{
    if(!rotMat->isOrthonormal()){
        auto orgMat = *rotMat;
        math::Matrix<3>::orthonormalize(rotMat, NUM_ORTHORELAX_LOOP);
        mWarning() << "Transform matrix is not orthonormal.\n original = " << orgMat
                   << ",\n orthonormalized = " << *rotMat;
    }
}
}  // end anonymous namespace

// MCNP式文字列から変換を生成。カンマ区切りで複数の行列の積を生成可能
math::Matrix<4> utils::generateTransformMatrix(const std::unordered_map<size_t, math::Matrix<4>> &trMap,
		const std::string &orgTrclStr)
{
    //mDebug() << "orgTrclStr=" << orgTrclStr;
	if(orgTrclStr.empty()) return math::Matrix<4>();
	std::string trclArgumentStr = utils::dequote(std::make_pair('(', ')'), orgTrclStr);
	auto trclStrVec = utils::splitString(std::make_pair('{', '}'), ",", trclArgumentStr, true);


	// cellに複数trclを適用する場合カンマで区切る。 "10 0 0, "など
	// ここでは順次Tr行列を作成・合成する。
	math::Matrix<4> matrix = math::Matrix<4>::IDENTITY();
	for(auto trclStr: trclStrVec) {
		utils::trim(&trclStr);

		auto tmpMatrix = math::Matrix<4>::IDENTITY();
		if(utils::isArithmetic(trclStr)) {
			// trclが数字ならばTR番号
			size_t trNum = utils::stringTo<size_t>(trclStr);
			if(trMap.find(trNum) != trMap.end()) {
				tmpMatrix = trMap.at(trNum);
			}
		} else {
			// それ以外の場合はTRカード引数文字列
			tmpMatrix = generateSingleTransformMatrix(trclStr, false);
		}

		matrix = matrix*tmpMatrix;
	}
	return matrix;
}

math::Matrix<4> utils::generateSingleTransformMatrix(const std::string &trstr, bool warnCompat)
{
    using Vec3 = math::Vector<3>;
//    mDebug() << "in GenTrMat trstr===" << trstr;
	auto str = trstr;
	utils::trim(&str);
	utils::tolower(&str); // Card生成までにはincludeを処理済みでなければならない。
	bool isDegreeInput = false;
	if(str.front() == '*') {
		isDegreeInput = true;
		str = str.substr(1);
	}
	std::vector<std::string> strVec = utils::splitString(std::make_pair('{', '}'), " ", str, true);

//    mDebug() << "strVec===========" << strVec;

	// TRの最大パラメータ数は13 最小は3、
	if(strVec.size() < 3 || strVec.size() > 13)  {
		throw std::invalid_argument(std::string("Argument size is invalid for Transformation string=")
									+ utils::concat(strVec, ",") + " size =" + std::to_string(strVec.size()));
	}

	// 平行移動3成分と行列成分9個の入力だが、行列には色々パターンがある。j入力も含めて
	/*
	 * 1. 全9要素入力
     * 2. 基底vector2個(値6個)入力すれば最後の1vectorは外積で生成される。
	 * 3. One vector each way in the matrix (5 values). The component in common must be less than 1.
	 *    MCNP will fill out the matrix by the Eulerian angles scheme.
	 * 4. vector1個(3要素)入力すれば、MCNPは適当な方法で他の2個のvectorを生成する。
	 * 5. 入力しない。このときは単位行列が設定される.
	 * また、0.001radian以上の非直交変換が検出された場合、警告を出す。
	 */
    std::vector<double> argVec;  // Default values.
    if(isDegreeInput) {
        argVec = std::vector<double>{0, 0, 0,   0, 90, 90,   90, 0, 90,   90, 90, 0,  1};
    } else {
        argVec = std::vector<double>{0, 0, 0,   1, 0, 0,   0, 1, 0,   0, 0, 1,  1};
    }
	std::vector<std::size_t> indices;  // argVecへ実際に入力されたindex
	/*
     * MCNPでの行列生成方法は以下の５通り
	 * 1．簡単にクリア
	 * 2．対応する。
	 * 3．Eulerian angle schemeがが良くわからない
	 * 4．は仕様がわからないからパス（ソースを読めばわかる?）
	 * 5．簡単にクリア
	 */
	for(std::size_t i = 0; i < strVec.size(); i++) {
		if(strVec.at(i) != "j") {
			argVec.at(i) = fort::eq(strVec.at(i));
			/*
			 * indicesはargVecへ入力されたindex。(デフォルト値ではない所のindex)
			 * これは回転行列部分に入力されたindexを知りたいので、
			 * 最初の0-2の平行移動部分(strVecのindex<4)と最後の入力値Mは記録しない
			 */
			if(i >= 3 && i != 12)indices.push_back(i-3); // ついでにmatrix部分の先頭がindex=0になるようにずらす。
		}
	}
    int lastValue = std::round(argVec.at(12));
    bool isPhitsSpecialTreatment2 = std::abs(lastValue) == 2;
    bool isPhitsSpecialTreatment3 = std::abs(lastValue) == 3;

    if(isDegreeInput && (!isPhitsSpecialTreatment2 && !isPhitsSpecialTreatment3)) {
		// 角度入力の場合該当部分をcos化する。
		for(size_t i = 3; i < argVec.size()-1; ++i) {
			argVec.at(i) = std::cos(math::toRadians(argVec.at(i)));
		}
	}
	std::vector<double> dispArgs(argVec.begin(), argVec.begin()+3);
	std::vector<double> rotArgs(argVec.begin() + 3, argVec.end()-1);

//    mDebug() << "dispArgs========" << dispArgs;
//    mDebug() << "rotArgs=========" << rotArgs;
	// ここの時点で1.と5.はクリア。
	// 次に6要素入力の処理。
	if(indices.size() == 6) {
		if(warnCompat) mWarning() << "Six elements input for rotation matrix is not phits compatible";
		// 入力された6要素が3個ずつ連なっており、かつ0or3or6から始まっているかチェック
		if(indices[2] != indices[1]+1 || indices[1] != indices[0]+1
		|| indices[5] != indices[4]+1 || indices[4] != indices[3]+1
		|| indices[0]%3 != 0 || indices[3]%3 != 0){
			std::cerr << "Error! 2 column vectors input in TR card is not implemented yet. " << std::endl;
			std::exit(EXIT_FAILURE);
		}
		math::Vector<3> vec1{rotArgs.at(indices[0]), rotArgs.at(indices[1]), rotArgs.at(indices[2])};
		math::Vector<3> vec2{rotArgs.at(indices[3]), rotArgs.at(indices[4]), rotArgs.at(indices[5])};
		math::Vector<3> vec3 = math::crossProd(vec1, vec2);
		// ここでindices[0-2]= {0, 1, 2}, indices[3-5]= {6, 7, 8} ならvec1×vec2は y方向の逆を向いてしまうので-1倍する
		if(indices[0] == 0 && indices[3] == 6) vec3 = -1*vec3;

		// これでvec1, vec2, vec3を行ベクトルにすれば3軸が直行した座標変換になる。
		std::vector<std::size_t> targetIndices {0, 1, 2, 3, 4, 5, 6, 7, 8};
		for(auto& ind: indices) {
			targetIndices.erase(std::remove(targetIndices.begin(), targetIndices.end(), ind), targetIndices.end());
		}
		assert(targetIndices.size() == 3);
		rotArgs.at(targetIndices.at(0)) = vec3.x();
		rotArgs.at(targetIndices.at(1)) = vec3.y();
		rotArgs.at(targetIndices.at(2)) = vec3.z();

	} else if (indices.size() < 6 && indices.size() > 0) {
		throw std::invalid_argument("Error! Eulerian input scheme are not implimented yet. Input more than 6 elements.");
	}
	/*
	 *  これで入力値がargVecに全て得られた。
	 *  あとはargVecの最後の要素に従ってアフィン変換行列を作成する。
	 */
	// 平行移動行列を作成

    math::Matrix<4> translationAffineMatrix{
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        dispArgs[0], dispArgs[1], dispArgs[2], 1
    };



    // ######### Create rotation matrix
    math::Matrix<4> rotationAffineMatrix = math::Matrix<4>::IDENTITY();

    if(isPhitsSpecialTreatment2) {
        /*
         * PHITS special treatment in case 13th-argument  == 2.
         * argVec[3-5] are rotation angle of Z, y, and X axis. (!CAUTION *Z*Y*X* order!)
         * if isDegreeInput == false, args are degrees, else radians.
         */
        if(isDegreeInput) for(size_t i = 3; i < 6; ++i) argVec.at(i) = math::toRadians(argVec.at(i));
        auto rot3 =  generateRotationMatrix2(math::Vector<3>{0,0,1}, argVec.at(3))
            *generateRotationMatrix2(math::Vector<3>{0,1,0}, argVec.at(4))
            *generateRotationMatrix2(math::Vector<3>{1,0,0}, argVec.at(5));

        orthogonalize(&rot3);
        rotationAffineMatrix.setRotationMatrix(rot3);
    } else if (isPhitsSpecialTreatment3) {
        /*
         * PHITS special treatment in case 13th-argument  == 3.
         * argvec[0-2] : translation vector
         * argVec[3-5] : center of rotation point
         * argVec[6,8,9] : rotation axis indices (0:no rotation, 1:x-axis, 2:y-axis, 3:z-axis). Users can rotate up to 3 times.
         * argVec[7,9,11] :are rotation angles of each rotation
         * if isDegreeInput == false, args are degrees, else radians.
         */
        static const std::array<Vec3, 3> rotAxes{Vec3{1,0,0}, Vec3{0,1,0}, Vec3{0,0,1}};
        // first:axis vector, second: rotation angle
        std::vector<std::pair<const Vec3* const, double>> rotAnglePairs;
        for(size_t i = 6; i <= 10; i+=2) {
            auto axisIndex = static_cast<int>(argVec.at(i));
            if(axisIndex == 0) continue;
            double angle = isDegreeInput ? math::toRadians(argVec.at(i+1)) : argVec.at(i+1);
            rotAnglePairs.emplace_back(std::make_pair(&rotAxes.at(axisIndex-1), angle));
        }
        math::Matrix<3> rot3 = math::Matrix<3>::IDENTITY();
        for(const auto& axisAndAngle: rotAnglePairs) {
//            mDebug() << "axisVec, angle===" << *axisAndAngle.first << math::toDegrees(axisAndAngle.second);
            rot3 = rot3*generateRotationMatrix2(*axisAndAngle.first, axisAndAngle.second);
        }
        orthogonalize(&rot3);
        rotationAffineMatrix.setRotationMatrix(rot3);
        Vec3 center{argVec.at(3), argVec.at(4), argVec.at(5)};
        auto centerizeMatrix = math::Matrix<4>::IDENTITY();
        centerizeMatrix.setTranslationVector(-center);
        auto deCenterizeMatrix = math::Matrix<4>::IDENTITY();
        deCenterizeMatrix.setTranslationVector(center);
        rotationAffineMatrix = centerizeMatrix*rotationAffineMatrix*deCenterizeMatrix;

    } else {
        math::Matrix<4>::array_type rotArray(math::Matrix<4>::IDENTITY().matrix());
        for(std::size_t i = 0; i < 9; i++) {
            rotArray[i/3][i%3] = (std::abs(rotArgs[i]) > math::EPS) ? rotArgs[i] : 0;
        }
        rotationAffineMatrix = math::Matrix<4>(rotArray);
        auto rot3 = rotationAffineMatrix.rotationMatrix();

        /*
         * MCNPでは行ベクトルが非独立の場合でも回転行列を生成する。
         * おそらく独立なベクトル２個があれば残りは適当にクロス積で作っていると思っていたが、
         * 実際はもっとわけのわからない方法で作られているのでエラーにする。
         * √2/2 -√2/2   0     0 1 0   √2/2 -√2/2  0     を
         * √2/2  0    -√2/2   0 1 0   √2/2   0    √2/2  に変換しているがこんなんわかるか
         *
         * 無効な行ベクトルを無視して外積で生成する方法を考えたがあまりにも結果が違うので不採用
         */
//        if(std::abs(rot3.determinant()) < math::Matrix<3>::EPS) {
//            mWarning() << "Given TR matrix is singular. matrix = " << rot3
//                       << ". Trying fix it....";
//            std::vector<size_t> invalidVectorIndices;
//            auto vx = rot3.rowVector(0), vy = rot3.rowVector(1), vz =rot3.rowVector(2);
//            if(math::isDependent(vx, vy)) invalidVectorIndices.push_back(1);
//            if(math::isDependent(vx, vz)) invalidVectorIndices.push_back(2);
//            if(math::isDependent(vy, vz)) invalidVectorIndices.push_back(2);
//            if(vx.isZero()) invalidVectorIndices.push_back(0);
//            if(vy.isZero()) invalidVectorIndices.push_back(1);
//            if(vz.isZero()) invalidVectorIndices.push_back(2);
//            // ゼロベクトルあるいは従属なベクトルが複数あればお手上げなので例外を投げる
//            if(invalidVectorIndices.size() >= 2) {
//                std::stringstream sserr;
//                sserr << "There is only one independent nonzero row vector. Matrix = " << rot3;
//                throw std::runtime_error(sserr.str());
//            }
//            mDebug() << "invalid index ===" << invalidVectorIndices.front();
//            if (invalidVectorIndices.front() == 0) {
//                vx = math::crossProd(vy, vz);
//            } else if (invalidVectorIndices.front() == 1) {
//                vy = math::crossProd(vz, vx);
//            } else if(invalidVectorIndices.front() == 2) {
//                vz = math::crossProd(vx.normalized(), vy);
//                mDebug() << "vz ===" << vz;
//            }
//            rot3 = math::Matrix<3>::fromRowVectors({vx, vy, vz});
//        }

        orthogonalize(&rot3);
        rotationAffineMatrix.setRotationMatrix(rot3);
    }

//    mDebug() << "dispMatrix=" << displacement;
//    mDebug() << "rotMatrix=" << rotation4;
	/*
	 *  TRカードの最後のエントリが負の場合
	 *  ・displacementは-1倍して先に適用、原点周り回転はその後
	 *  TRカードの最後のエントリが正の場合
	 *	・原点周り回転が先、displacementはその後そのまま適用
	 *
	 */
	math::Matrix<4> matrix = math::Matrix<4>::IDENTITY();

    if(lastValue < 0) {
        math::Matrix<4>::array_type tmpArray = translationAffineMatrix.matrix();
		tmpArray[3][0] *= -1;
		tmpArray[3][1] *= -1;
		tmpArray[3][2] *= -1;
        translationAffineMatrix = math::Matrix<4>(tmpArray);
        matrix = translationAffineMatrix*rotationAffineMatrix;
    } else {
        matrix = rotationAffineMatrix*translationAffineMatrix;
	}
//    mDebug() << "TR=" << matrix;
	return matrix;
}

std::string utils::toTrclString(const math::Matrix<4> &matrix)
{
	std::stringstream ss;
	auto trVec = matrix.translationVector();
	ss << trVec.x() << " " << trVec.y() << " " << trVec.z() << " ";

	for(size_t i = 0; i < 3; ++i) {
		for(size_t j = 0; j < 3; ++j) {
			ss << " " << utils::toString(matrix(i, j));
		}
	}
	return ss.str();
}

math::Matrix<4> utils::generateTransformMatrix(const std::string &trstr)
{
	return generateTransformMatrix(std::unordered_map<size_t, math::Matrix<4>>(), trstr);
}

