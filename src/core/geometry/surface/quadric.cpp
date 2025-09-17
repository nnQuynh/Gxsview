/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "quadric.hpp"

#include <algorithm>
#include <functional>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

#include "plane.hpp"
#include "core/utils/message.hpp"
#include "core/utils/numeric_utils.hpp"
#include "core/geometry/cell/track.hpp"
#include "core/geometry/surface/quadricbs/quadricbs_utils.hpp"
// rank3 bounding surfaces
#include "core/geometry/surface/quadricbs/bs_ellipsoid.hpp"
#include "core/geometry/surface/quadricbs/bs_hyperboloid1.hpp"
#include "core/geometry/surface/quadricbs/bs_hyperboloid2.hpp"
#include "core/geometry/surface/quadricbs/bs_ellipticalcone.hpp"
// rank2
#include "core/geometry/surface/quadricbs/bs_hyperbolicparaboloid.hpp"
#include "core/geometry/surface/quadricbs/bs_ellipticparaboloid.hpp"
#include "core/geometry/surface/quadricbs/bs_ellipticcylinder.hpp"
#include "core/geometry/surface/quadricbs/bs_hyperboliccylinder.hpp"
#include "core/geometry/surface/quadricbs/bs_intersectiongplanes.hpp"
#include "core/geometry/surface/quadricbs/bs_emptyorwholespace.hpp"
// rank1
#include "core/geometry/surface/quadricbs/bs_paraboliccylinder.hpp"
#include "core/geometry/surface/quadricbs/bs_parallelplanes.hpp"
#include "core/geometry/surface/quadricbs/bs_plane.hpp"

namespace {
template<class T> using vec = std::vector<T>;
using bp_set_type = std::vector<std::vector<geom::Plane>> ;
}

geom::Quadric::Quadric(const std::string &name, const std::vector<double> &params, bool doInit)
    :Surface("QUADRIC", name), qtype_(QTYPE::UNDEFINED), isInverted_(false), bb_(geom::BoundingBox::universalBox())
{

	if(params.size() != 10) {
		throw std::invalid_argument(std::string("Quadric surface requires 10 params but ")
									+ std::to_string(params.size()) + " are gvien.");
	}
	A_ = params.at(0);
	B_ = params.at(1);
	C_ = params.at(2);
	D_ = params.at(3);
	E_ = params.at(4);
	F_ = params.at(5);
	G_ = params.at(6);
	H_ = params.at(7);
	J_ = params.at(8);
	K_ = params.at(9);
    if(doInit) init();
}


void geom::Quadric::init()
{
    using Vec3 = math::Vector<3>;
    /*
     * 多項式の係数を保持し、前後、交差判定にはそれを使うが、それとは別個にboundingPlane計算と
     * CGSモデル作成のために対角化行列を保持する。このmatrixは粒子との交差判定などには使用しない。
     * コンストラクタではどこまで計算するか？
     * ・二次曲面の種類を表すenum
     * ・標準化空間へのAffine変換行列
     * ・標準化空間での多項式の係数
     * ・標準化するときに内外が逆転する場合があるのでそのフラグ
     * を取得・保持する。
     */
    auto IsNonzeroPositive = [](double val) {return val > math::EPS;};
    math::Matrix<3> qfPrincipal = math::Matrix<3> {  // Matrix of the principal part
            A_,     0.5*D_, 0.5*F_,
            0.5*D_, B_,     0.5*E_,
            0.5*F_, 0.5*E_,     C_
        };
    math::Matrix<4> qfMatrix = math::Matrix<4> {  // Matrix of the quadric form
            A_,     0.5*D_, 0.5*F_, 0.5*G_,
            0.5*D_, B_,     0.5*E_, 0.5*H_,
            0.5*F_, 0.5*E_,     C_, 0.5*J_,
            0.5*G_, 0.5*H_, 0.5*J_, K_
        };

//    mDebug() << "A=" << A_ << "B="<<B_ << "C="<<C_
//             << "D=" << D_ << "E="<<E_ << "F="<<F_
//             << "G=" << G_ << "H="<<H_ << "J="<<J_
//             << "K=" << K_;


    std::vector<double> evalues;            // Eigen values
    std::vector<math::Vector<3>> evectors;  // Eigen vectors
    qfPrincipal.symEigenVV(&evalues, &evectors, true, true);
    /*
     * symEigenVVは固有値、固有ベクトルについて順序を
     * 「固有値の大きい順かつ0は末尾」になるようにソートしている。
     * rank落ちしている場合evaluesに0が入る場合があるので
     */
//    mDebug() << "symEigenVVの計算した固有値=======" << evalues;
//    mDebug() << "symEigenVVの計算した固有ベクトル:";
//    for(const auto &v: evectors) {
//        mDebug() << "v===" << v;
//    }
//    mDebug() << "qfPrincipal.rank====" << qfPrincipal.rank();

    // symEigenVVでは固有ベクトルはサイズ1に規格化されている
    // ここではさらに固有ベクトル空間が右手系の正規直交系になるように再規格化する
    if(evectors.size() == 3) {
        if(math::scalarTriProd(evectors.at(0), evectors.at(1), evectors.at(2)) < 0) {
            evectors.at(2) *= -1.0;
        }
    }


    int rankMatrix = qfMatrix.rank();
    int rankPrincipal = qfPrincipal.rank();

    // 数値的安定性を確保するため固有値のゼロ判定は倍精度の半分桁程度とする。
    // 主要部、二次形式のランクも↑のゼロ判定丸めに応じた形で修正しなければならない。
    static const double CRITERION = std::pow(0.1, static_cast<int>(std::numeric_limits<double>::digits10*0.5) - 1);
    for(auto &evalue: evalues) {
//        if(std::abs(evalue) < math::Vector<3>::eps()*1000) {  // ランク落ち
        if(std::abs(evalue) < CRITERION && std::abs(evalue) > std::numeric_limits<double>::epsilon()) {  // ランク落ち
            // 数値の丸めで固有値を０にする場合、矛盾しないように主要部、行列両方のrankを落とす必要がある
            evalue = 0;
            --rankPrincipal;
            --rankMatrix;
        }
    }



    /* 回転行列は固有ベクトルを行ベクトルとしてPを作成した場合 P    *A* P^-1 が対角行列となる
     * 同様に    固有ベクトルを列ベクトルとしてPを作成した場合 P^-1 *A* P    が対角行列となる。
     * 教科書の定式化では標準化空間への変換は位置ベクトルを列ベクトルで表し、
     * Pは固有列ベクトルから作成している。つまり変換は以下の式である。
     *  (x)     (x')   (l)
     *  (y) = P (y') + (m)
     *  (z)     (z')   (n)
     * 標準化空間で生成されたBounding Planeはこの回転行列Pと並進ベクトル(lmn)の逆変換を適用する必要がある。
     *
     * 当コードでどう扱うかであるが、定式化は自分でやったところも含めて列ベクトルベースでやっている。
     * 従って実装もそれに従い、PAP-1が対角行列となるように、対角化行列(=回転行列を決める)
     * ・アフィン変換の引数となる行列は行ベクトルに対する変換行列であることに留意
     */
     // MatrixのコンストラクタでVectorのarrayを採る場合は行ベクトルからの生成に相当する
     // 従って転置して、列ベクトルで生成したことと同値にする。
     // よって rotation.inverse * A * rotation が対角行列
//    auto rotation = (math::Matrix<3>{std::array<math::Vector<3>, 3>{evectors.at(0), evectors.at(1), evectors.at(2)}}).transposed();
    auto rotation = (math::Matrix<3>::fromRowVectors({evectors.at(0), evectors.at(1), evectors.at(2)})).transposed();

//    mDebug() << "主要部行列 ===" << qfPrincipal;
//    mDebug() << "主要部rank ===" << rankPrincipal;
//    mDebug() << "主要部固有値 ===" << evalues;
//    mDebug() << "主要部固有ベクトル1" <<  evectors.at(0);
//    mDebug() << "主要部固有ベクトル2" <<  evectors.at(1);
//    mDebug() << "主要部固有ベクトル3" <<  evectors.at(2);
//    mDebug() << "二次形式行列 =" << qfMatrix;
//    mDebug() << "二次形式rank ===" << rankMatrix;
//    mDebug() << "標準化空間への回転===" << rotation;

    /*
     * 結局の所、「主要部ランク」と「主要部の非ゼロ固有値数」だけではなく、「二次形式ランク」との整合性も必要になる。
     * また微妙な微小固有値をどう処理するかという問題もある。
     *
     * 方法
     * 　　得られた固有値に微小値がある場合ゼロに丸める。丸めた回数だけ主要部、二次形式のランクを下げる。←を採用
     *
     * とりあえずこの方法でうまく行くが釈然としないものはある。
     */


    /*
     *  固有値を並べ替えると固有ベクトルも並べ変わり、カイラリティが変化する場合があるので
     * 右手系正規直交系になるように定数倍する必要がある。
     */


    if(rankPrincipal == 3) {          // 1点, 楕円錐 or 空集合、楕円面、一葉双曲面、二葉双曲面
        // rankPrincipal が 3なら主要部はフルランクで、主要部の逆行列で一次の項を消すように並進変換が求まる。
        // この変数"translation"は実空間→標準化空間の並進として定義する。
        math::Vector<3> translation = math::Vector<3>{0.5*G_, 0.5*H_, 0.5*J_}*qfPrincipal.inverse().transposed();
        // rankPrincipal == 3 なら qfPrincipalはフルランクなのでdet != 0 は明らか。
        double d = qfMatrix.determinant()/qfPrincipal.determinant();
        realToNormalMatrix_ = math::createAffineMatrix(rotation, translation, false);

        if(rankMatrix == 4) {  //空集合、楕円、一葉、二葉双曲面
            /*
              * A, A~にランク落ちがないので
              * 二次形式： λx^2 + μy^2 + νz^2 + |~A|/|A| と標準化される。
              * 並進ベクトル： -1*A^-1(l,m,n)
              *
              *  わかりやすいようにdが-1になるように係数を規格化する。
              * この時元のd > 0 なら負の定数で規格化することになるので内外が逆転する。
               *内外が反転しても、形状は変化しない(affine行列も変化しない)
              */
            if(d > 0) isInverted_ = true;

            std::vector<double> coeffA{-1*evalues.at(0)/d, -1*evalues.at(1)/d, -1*evalues.at(2)/d};
            d = -1; // -1*d/d = -1
            int numPositiveCoeffA = static_cast<int>(std::count_if(coeffA.cbegin(), coeffA.cend(), IsNonzeroPositive));

            // 以下の定式化ではevaluesは降順を前提としているので、dを-1に規格化した後再度sortする必要が有り、
            // かつそれに合うように回転行列も並べ替えなければならない。
            // rotationは列固有ベクトルを並べて作っているので、その順序を変更する。
            // ※並進部分は並べ替えには依存しない！定式化結果を参照。
            std::vector<size_t> indices{0, 1, 2};  // evaluesを降順ソートした時のソート後インデックス
            std::sort(indices.begin(), indices.end(), [&coeffA](size_t i1, size_t i2){return coeffA[i1] > coeffA[i2];});
            std::sort(coeffA.begin(), coeffA.end(), [](double ev1, double ev2){return ev1 > ev2;});
            std::array<math::Vector<3>, 3> colVecs;
            for(size_t i = 0; i < indices.size(); ++i) colVecs.at(i) = rotation.colVector(indices.at(i));
            if(math::scalarTriProd(colVecs[0], colVecs[1], colVecs[2]) < 0) colVecs[2] *= -1.0;
            auto newRot = math::Matrix<3>::fromColVectors({colVecs[0], colVecs[1], colVecs[2]});
            // 固有値を降順にソートした結果、実→標変換行列も更新される
            realToNormalMatrix_ = math::createAffineMatrix(newRot, translation, false);

            if(numPositiveCoeffA == 3) {  // 楕円面
                qtype_ = geom::Quadric::QTYPE::ELLIPSOID;
                // 陰関数は λx^2 + μy^2 + νz^2 -1 = 0
                params_ = coeffA; // coeffAは同符号なので再規格化不要
            } else if (numPositiveCoeffA == 2) {  // 一葉双曲面
                qtype_ = geom::Quadric::QTYPE::HYPERBOLOID_ONE;
                // 陰関数は λx^2 + μy^2 - νz^2 -1 = 0
                params_ = std::vector<double>{coeffA.at(0), coeffA.at(1), -1*coeffA.at(2)}; // λ,μ,ν > 0
            } else if (numPositiveCoeffA == 1) {  // 二葉双曲面
                qtype_ = geom::Quadric::QTYPE::HYPERBOLOID_TWO;
                // 陰関数は λx^2 - μy^2 - νz^2 = 1  ※二葉双曲面は外側の方が比較的閉じている(一葉双曲面の逆)
                params_ = std::vector<double>{coeffA.at(0), -1*coeffA.at(1), -1*coeffA.at(2)};
            } else if (numPositiveCoeffA == 0) {  // 空集合
                qtype_ = geom::Quadric::QTYPE::EMPTY_SET;
            }
            // rankMatrix == 4 おわり

        } else if(rankMatrix == 3) {  // 点、楕円錐面
            // 二次形式行列がランク落ちしてd = det|A|/det|A~| = 0 なのでdの値で規格化はできない
            int numPositiveValues = static_cast<int>(std::count_if(evalues.cbegin(), evalues.cend(), IsNonzeroPositive));
            if(numPositiveValues == 3 || numPositiveValues == 0) {  // 一点
                // ここでnumPositiveValuesが3か0になったらになったらx=y=z=0の一点になる。
                qtype_ = geom::Quadric::QTYPE::POINT;
            } else if(numPositiveValues == 2 || numPositiveValues == 1) {  // 楕円錐
                qtype_ = geom::Quadric::QTYPE::ELLIPTICAL_CONE;
                // ・numPositiveValuesが2ならば陰関数は λx^2 + μy^2 - νz^2 = 0 で z方向円錐
                // ・numPositiveValuesが1ならば陰関数は λx^2 - μy^2 - νz^2 = 0 で x方向円錐の内外反転
                // 故に後者の場合、軸がz'方向になるように回転をかけてZ軸円錐に変換して処理する。
                // z=const断面での形状は楕円なのでx',y'どちらが長軸にきても特に問題はない
                // 要するにy'軸周り90度回転してx'とz'を入れ替えれば良い。
                if(numPositiveValues == 1) {
                    // 回転
                    auto rot90 = math::generateRotationMatrix2(math::Vector<3>{0, 1, 0}, 0.5*math::PI);
                    realToNormalMatrix_ = math::createAffineMatrix(rotation*rot90, translation, false);
                    std::swap(evalues.at(0), evalues.at(2));
                    //規格化
                    for(auto &evalue: evalues) evalue *= -1;
                    isInverted_ = true;
                }
                // 陰関数は λx^2 + μy^2 - νz^2 = 0
                params_ = std::vector<double>{evalues.at(0), evalues.at(1), -evalues.at(2)};
            }
        }  // rankMatrix == 3 終わり
        // rankPrincipal == 3 終わり

    } else if (rankPrincipal == 2) {  // 直線、交差2平面  or 楕円柱、双曲柱 or 楕円放物面、双曲放物面
        /*
          * 主要部のランクが2ならばランク落ちしていて主要部行列の逆行列は存在せず、
          * 標準化空間での並進移動もrankMatrix依存なので暫定的な平行移動pqrを与える。
          */
        double d = K_;
        // ここは本来列ベクトルに対してrotation.transposed()を作用させるところであるが、
        // pqrは行ベクトルなのでtransposedのtransposedで元に戻ったものが後ろから作用させられる。
        math::Vector<3> pqr = math::Vector<3>{0.5*G_, 0.5*H_, 0.5*J_}*rotation;
        double p = pqr.x(), q = pqr.y(), r = pqr.z();

        if(rankMatrix == 4) {  // 楕円放物面 or 双曲放物面  a*x^2 + b*y^2 + 2*r*z = 0 型
            math::Vector<3> newTranslation
                    = math::Vector<3>{
                    p/evalues.at(0),
                    q/evalues.at(1),
                    0.5/r*(d - p*p/evalues.at(0) - q*q/evalues.at(1))
            }*rotation.transposed();
            realToNormalMatrix_ = math::createAffineMatrix(rotation, newTranslation, false);

            // rは正負どちらもあり得て、面がｚの＋側に広がりを持つか-側に広がりを持つかの違い
            // xの係数を正に揃える。この時符号が反転したら内外も反転する
            if(evalues.at(0) < 0) {
                evalues.at(0) *= -1.0;
                evalues.at(1) *= -1.0;
                r *= -1;
                isInverted_ = true;
            }
            //ここで楕円放物面か双曲放物面か判定。2個の固有値が同符号なら楕円
            if(evalues.at(0)*evalues.at(1) > 0) { // 楕円放物面
                qtype_ = geom::Quadric::QTYPE::ELLIPTIC_PARABOLOID;
                // 陰関数 λ*x^2 + μ*y^2 + 2*rz = 0  但し λμは非負、rは非ゼロ
                params_ = std::vector<double>{evalues.at(0), evalues.at(1), r};  // {λ, μ, r}

            } else {  // 双曲放物面
                qtype_ = geom::Quadric::QTYPE::HYPERBOLIC_PARABOLOID;
                // 陰関数 λ*x^2 - μ*y^2 + 2*rz = 0  但し λμは非負、rは非ゼロ
                params_ = std::vector<double>{evalues.at(0), -evalues.at(1), r};
                // 双曲放物面のbounding surfacesは全空間のみ実装なのでparams_は設定しない。(今は)
            }
        } else if(rankMatrix == 3) {  // 楕円/双曲柱面   a*x^2 + b*y^2 + d = 0 型
            // rank(A)が2なので固有値は2個。二次の係数も2個 
            math::Vector<3> newTranslation
                = math::Vector<3>{
                    p/evalues.at(0), q/evalues.at(1), 0  // z方向には対称かつ無限に続くので並進はしてもしなくても変わらない。
                }*rotation.transposed(); // 後ろからの作用なのでtransposedさせたものを適用
            // 敢えて言うならここのrotation.transposed()は 本来的にはrotation.inverse().inverse()
            realToNormalMatrix_ = math::createAffineMatrix(rotation, newTranslation, false);
            // 定数項をkにまとめる。
            double k = d - p*p/evalues.at(0) - q*q/evalues.at(1);
            assert(std::abs(k) > math::EPS);  // ここへ来てkがゼロはありえない(空集合になる)
            if(evalues.at(0)*evalues.at(1) > 0) {
                // ２個の固有値が等符号なら楕円柱か空集合
                // x,yの係数が正になるように符号を揃える
                if(evalues.at(0) < 0) {
                    evalues.at(0) *= -1;
                    evalues.at(1) *= -1;
                    k *= -1;
                    isInverted_ = true;
                }
                // x,y の係数を規格化した後にkが正なら内側は空集合、外側は全空間
                if(k < 0) {
                    // 陰関数は λx^2 + μy^2 -1 = 0  λ、μ > 0
                    qtype_ = geom::Quadric::QTYPE::ELLIPTIC_CYLINDER;
                    params_ = std::vector<double>{-evalues.at(0)/k, -evalues.at(1)/k};
                } else {
                    // kが正なら内側は空集合、外側は全空間
                    qtype_ = geom::Quadric::QTYPE::EMPTY_SET;
                }
                // 楕円柱終わり

            } else {
                // 固有値が異符号なら双極柱
                qtype_ = geom::Quadric::QTYPE::HYPERBOLIC_CYLINDER;
                std::vector<double> coeff{evalues.at(0), evalues.at(1)};
                // kが-1になるように規格化
                coeff.at(0) /= -k;
                coeff.at(1) /= -k;
                // 本来evalues[0] > evalues[1]だがk>0の場合、規格化で正負と大小が逆転する
                // 故に現在のcoeffが大きい方がx軸に来るように回転させる。
                if(k > 0) {
                    isInverted_ = true;
                    realToNormalMatrix_
                            = math::createAffineMatrix(
                                rotation*math::generateRotationMatrix2(Vec3{0, 0, 1}, 0.5*math::PI),
                                pqr,
                                false);
                    std::swap(coeff.at(0), coeff.at(1));
                }
                // λx^2 - μy^2 -1 = 0  {λ、μ} > 0
                params_ = std::vector<double>{coeff.at(0), -coeff.at(1)};
            }

        } else if(rankMatrix == 2) { // 一直線 or 交わる２平面
            // 並進はrankMatrix==3と同じ
            math::Vector<3> newTranslation
                = math::Vector<3>{
                    p/evalues.at(0), q/evalues.at(1), 0
                }*rotation.transposed();
            realToNormalMatrix_ = math::createAffineMatrix(rotation, newTranslation, false);
            // λ、μが同符号なら直線、そうでなければ交わる2面
            if(evalues.at(0)*evalues.at(1) > 0) { // 直線
                qtype_ = geom::Quadric::QTYPE::LINE;
            } else {  // 2面平面
                qtype_ = geom::Quadric::QTYPE::INTERSECTING_PLANES;
                // xの係数が正になるように定数倍する。規格化定数によっては内外が反転する。
                if(evalues.at(0) < evalues.at(1)) {
                    isInverted_ = true;
                    for(auto & ev: evalues) ev *= -1.0;
//                    realToNormalMatrix_
//                            = math::createAffineMatrix(
//                                realToNormalMatrix_.rotationMatrix()*math::generateRotationMatrix2(Vec3{0, 0, 1}, 0.5*math::PI),
//                                realToNormalMatrix_.translationVector());
                }
                // λx^2 -μy^2 =0   λ,μ >0
                params_ = std::vector<double>{-evalues.at(0)/evalues.at(1)};
            }
        }
        // 主要部ランク=2終わり
    } else if (rankPrincipal == 1) {  // 放物柱 or 1平面 or 平行2平面
        mDebug() << "initial rotation===" << rotation;
        Vec3 pqr = Vec3{0.5*G_, 0.5*H_, 0.5*J_}*rotation;
        double d = K_;
        double p = pqr.x(), q = pqr.y(), r = pqr.z();
        if(rankMatrix == 3) { // 放物柱 λx^2 + 2rz = 0
            qtype_ = geom::Quadric::QTYPE::PARABOLIC_CYLINDER;
            double lamb = evalues.at(0);
            // 放物柱面.ここではpqrのqかrはゼロ。qがゼロになるように適当に変換する。
            if(std::abs(q) > std::abs(r)) {
                // pqrのqrが入れ替わるようにrotation行列の2列3列を交換する。固有値は元々どちらもゼロ
                auto col1 = rotation.colVector(0);
                auto col2 = rotation.colVector(2);
                auto col3 = rotation.colVector(1);
                // 正規直交系になるように再規格化
                if(math::scalarTriProd(col1, col2, col3) < 0) col3 *= -1.0;
                rotation = math::Matrix<3>::fromColVectors({col1, col2, col3});
                pqr = Vec3{0.5*G_, 0.5*H_, 0.5*J_}*rotation;
                p = pqr.x();
                r = pqr.z();  // rotationが変わったのでpqrも再計算する
            }
            Vec3 newTranslation = Vec3{p/lamb, 0, 0.5*r*(d-p*p/lamb)};
            realToNormalMatrix_ = math::createAffineMatrix(rotation, newTranslation, false);
            // lamb (x二次の係数)が正になるようになるように規格化
            if(lamb < 0) {
                lamb *= -1;
                r *= -1;
                isInverted_ = true;
            }
            // 陰関数 = λx^2 + 2rz = 0
            params_ = std::vector<double>{lamb, r};  // {λ, r}, λ > 0
            // 放物柱終わり

        } else if (rankMatrix == 2) { // 平行２平面か空集合 λx'^2 + k = 0
            double k = d - p*p/evalues.at(0); // 定数項
            assert(std::abs(k) >  0);
            // まずxの二次の係数が正になるように規格化
            if(evalues.at(0) < 0) {
                evalues.at(0) *= -1;
                k *= -1;
                isInverted_ = true;
            }
            double lamb = evalues.at(0);
            realToNormalMatrix_ = math::createAffineMatrix(rotation, Vec3{p/lamb, 0, 0});
            // ここで陰関数は λx'^2 + k = 0  (kは非ゼロ, λは非負)となっている。のでkの符号で場合分け
            if(k < 0) { // 平行2平面
                qtype_ = geom::Quadric::QTYPE::PARALLEL_PLANES;
                // 陰関数はλx^2 - k = 0, λ, k は非負
                params_ = std::vector<double>{lamb, -k};  // x^2の係数。非負

            } else {  // 空集合
                qtype_ = geom::Quadric::QTYPE::EMPTY_SET;
            }
            // 平行2平面終わり
        } else if(rankMatrix == 1) { // 1平面
            // λx^2 = 0
            qtype_ = geom::Quadric::QTYPE::PLANE;
            realToNormalMatrix_ = math::createAffineMatrix(rotation, Vec3{0, 0, 0});
            if(evalues.at(0) < 0) {
                evalues.at(0) *= -1;
                isInverted_ = true;
            }
            params_ = std::vector<double>{evalues.at(0)};
        }
        // 主要部ランク = 1 終わり
    } else if (rankPrincipal == 0) {  // 1平面 or 空集合
        auto normal = Vec3{G_, H_, J_};
        auto d = K_;
        // 主要部ランクが0、つまり主要部行列がゼロ行列の場合GQは単なる1平面
        realToNormalMatrix_ = math::Matrix<4>::IDENTITY();
        // 標準化の必要なし。標準化空間→実空間への変換も不要。
        if(rankMatrix == 2) {
            qtype_ = geom::Quadric::QTYPE::PLANE;
            params_ = std::vector<double>{normal.x(), normal.y(), normal.z(), d};  // ax + by + cz + d =0
            // rank(~A)=2ならl,m,nのいずれかは非ゼロなので1平面
        } else if(rankMatrix <= 1) {
            // rank(~A)=1ならl=m=n=0,   rank(~A)=0なら係数、定数項全て0なので図形として意味なし
            qtype_ = geom::Quadric::QTYPE::EMPTY_SET;
        }
    }
    // おわり
    assert(qtype_ != QTYPE::UNDEFINED);
    mDebug() << "GQ surface" << name_ << "is" << QtypeToStr(qtype_);

    boundingPlaneVectors_ = boundingPlanes();
}


std::vector<std::vector<std::shared_ptr<geom::Plane>>> geom::Quadric::boundingPlanes()
{
    using vv_planep_type = std::vector<std::vector<std::shared_ptr<geom::Plane>>>;
    using bvv_func_type = std::function<void(const std::vector<double>&, const bool, BoundingBox*, vv_planep_type*)>;
    static const std::unordered_map<QTYPE, bvv_func_type> funcMap {
        // rank(A) == 3
        {QTYPE::ELLIPSOID, createEllipsoidBoundingVecs},
        {QTYPE::HYPERBOLOID_ONE, createHyperboloid1BoundingVecs},
        {QTYPE::HYPERBOLOID_TWO, createHyperboloid2BoundingVecs},
        {QTYPE::ELLIPTICAL_CONE, createEllipticalConeBoundingVecs},
        {QTYPE::POINT, createEmptyOrWholespaceBoundingVecs},  // insideならempty, outsideならwholespace
        // rank(A) == 2
        {QTYPE::ELLIPTIC_PARABOLOID, createEllipticParaboloidBoundingVecs},
        {QTYPE::HYPERBOLIC_PARABOLOID, createHyperbolicParaboloidBoundingVecs},
        {QTYPE::ELLIPTIC_CYLINDER, createEllipticCylinerBoundingVecs},
        {QTYPE::HYPERBOLIC_CYLINDER, createHyperbolicCylinerBoundingVecs},
        {QTYPE::INTERSECTING_PLANES, createIntersectingPlanesBoundingVecs},
        {QTYPE::LINE, createEmptyOrWholespaceBoundingVecs},
        // rank(A)==1
        {QTYPE::PARABOLIC_CYLINDER, createParabolicCylinderBoundingVecs},
        {QTYPE::PARALLEL_PLANES, createParallelPlanesBoundingVecs},
        {QTYPE::PLANE, createPlaneBoundingVecs},  // rank(A)==0のplaneもここで処理
        // rank(A)==0,
        {QTYPE::EMPTY_SET, createEmptyOrWholespaceBoundingVecs},
        {QTYPE::WHOLE_SPACE, createWholespaceOrEmptyBoundingVecs}
    };

    std::vector<std::vector<std::shared_ptr<geom::Plane>>> boundingPlaneVecs;
    auto it = funcMap.find(qtype_);
    if(it != funcMap.end()) {
        it->second(params_, (reversed_ != isInverted_), &bb_, &boundingPlaneVecs);
    } else {
        mWarning() << "The bounding planes for qtype===" << Quadric::QtypeToStr(qtype_)
                   << "is not implemented.";
        boundingPlaneVecs = bsutils::WHOLESPACE();
    }

    auto normToRealMatrix = math::inverseAffineMatrix(realToNormalMatrix_);
    bb_.transform(normToRealMatrix);
    for(auto &planeVector: boundingPlaneVecs) {
        for(auto &plane: planeVector) {
            plane->transform(normToRealMatrix);
        }
    }

    if(boundingPlaneVecs.empty()) {
        mWarning() << "Surface ===" << this->name() << "Calculation of boundingPlanes() for This type of quadric is not implemented.";
        return std::vector<std::vector<std::shared_ptr<geom::Plane>>>{};
    } else {
        return boundingPlaneVecs;
    }
}





#ifdef USE_CSGJS
#include <functional>
#include "quadriccsg/csg_ellipsoid.hpp"
#include "quadriccsg/csg_hyperboloid1.hpp"
#include "quadriccsg/csg_hyperboloid2.hpp"
#include "quadriccsg/csg_ellipticalcone.hpp"
#include "quadriccsg/csg_intersectingplanes.hpp"
#include "quadriccsg/csg_ellipticcylinder.hpp"
#include "quadriccsg/csg_hyperboliccylinder.hpp"
#include "quadriccsg/csg_ellipticparaboloid.hpp"
#include "quadriccsg/csg_hyperbolicparaboloid.hpp"
#include "quadriccsg/csg_paraboliccylinder.hpp"
#include "quadriccsg/csg_parallelplanes.hpp"
#include "quadriccsg/csg_plane.hpp"
std::shared_ptr<csgjs::Model> returnEmptyModel(geom::Quadric::QTYPE qtype, const std::vector<double> &p, const math::Matrix<4> &m,
                                               int div, const geom::BoundingBox &bb, bool b)
{
    (void) p;
    (void) m;
    (void) div;
    (void) bb;
    (void) b;
    mWarning() << "QTYPE===" << geom::Quadric::QtypeToStr(qtype)  << "returns empty  model.";
    return std::make_shared<csgjs::Model>(csgjs::Model());
}
std::shared_ptr<csgjs::Model> geom::Quadric::constructCsgModel(int div, const BoundingBox &bb) const
{
    if(bb.volume() < math::EPS) return std::make_shared<csgjs::Model>();

    using namespace std::placeholders;
    using model_ptr = std::shared_ptr<csgjs::Model>;
    using func_type = std::function<model_ptr(const std::vector<double> &, math::Matrix<4>, int, geom::BoundingBox, bool)>;
    static std::unordered_map<QTYPE, func_type> funcMap{
        // rank3
        {QTYPE::ELLIPSOID, geom::createEllipsoid},
        {QTYPE::HYPERBOLOID_ONE, geom::createHyperboloid1},
        {QTYPE::HYPERBOLOID_TWO, geom::createHyperboloid2},
        {QTYPE::ELLIPTICAL_CONE, geom::createEllipticalCone},
        {QTYPE::POINT, std::bind(returnEmptyModel, QTYPE::POINT, _1, _2, _3, _4, _5)},
        {QTYPE::EMPTY_SET, std::bind(returnEmptyModel, QTYPE::EMPTY_SET, _1, _2, _3, _4, _5)},
        // rank2
        {QTYPE::LINE, std::bind(returnEmptyModel, QTYPE::LINE, _1, _2, _3, _4, _5)},
        {QTYPE::INTERSECTING_PLANES, createIntersectingPlanes},
        {QTYPE::ELLIPTIC_CYLINDER, createEllipticCylinder},
        {QTYPE::HYPERBOLIC_CYLINDER, createHyperbolicCylinder},
        {QTYPE::ELLIPTIC_PARABOLOID, createEllipticParaboloid},
        {QTYPE::HYPERBOLIC_PARABOLOID, createHyperbolicParaboloid},
        // rank1
        {QTYPE::PARABOLIC_CYLINDER, createParabolicCylinder},
        {QTYPE::PARALLEL_PLANES, createParallelPlanes},
        {QTYPE::PLANE, createPlane},  // planeにはrank0とrank1がありパラメータ数が違うので注意
//        // rank0,
//        {QTYPE::WHOLE_SPACE, createWholespaceOrEmpty}

     // FIXME 全空間と空集合に対応する表現はなにか？？？？？？
     // 多分 nullptrとからのcsgjs::Modelだとは思うが確実ではない
     // nullptrが来た時の挙動はLogicalExpressionの実装次第だが空のmodelの演算時挙動は要確認。
     // 今の実装ではそもそもsegvの可能性もある。
    };

    BoundingBox tmpBB = bb; // MSVC2017ではconst BB& → BB へ暗黙コピーするとエラーなので明示的に詰め替える
    auto it = funcMap.find(qtype_);
    if(it != funcMap.end()) {
        return it->second(params_, math::inverseAffineMatrix(realToNormalMatrix_), div, tmpBB, (reversed_ != isInverted_));
    } else {
        std::string message = "Construction of CSG model for this quadric surface has not been implemented yet, qtype = ";
        throw std::runtime_error(message + Quadric::QtypeToStr(qtype_));
    }
}
#endif  // end USE_CSGJS

std::string geom::Quadric::QtypeToStr(geom::Quadric::QTYPE qtype)
{
    static const std::unordered_map<QTYPE, std::string> qtmap{
        {QTYPE::UNDEFINED, "undefined"}, {QTYPE::WHOLE_SPACE, "whole_space"},  // 未定義、全空間
        {QTYPE::EMPTY_SET, "empty_set"}, {QTYPE::PLANE,"plane"},   // 空集合 1平面、
        {QTYPE::PARALLEL_PLANES, "parallel_planes"}, {QTYPE::INTERSECTING_PLANES, "intersecting_planes"},
        {QTYPE::LINE, "line"}, {QTYPE::POINT, "point"},
        {QTYPE::PARABOLIC_CYLINDER, "parabolic_cylinder"}, {QTYPE::ELLIPTIC_CYLINDER, "elliptic_cylinder"},
        {QTYPE::HYPERBOLIC_CYLINDER, "hyperbolic_cylinder"},   // 放物柱、楕円柱, 双曲柱、
        {QTYPE::ELLIPTIC_PARABOLOID, "elliptic_paraboloid"}, {QTYPE::HYPERBOLIC_PARABOLOID, "hyperbolic_paraboloid"},
        {QTYPE::ELLIPTICAL_CONE, "elliptical_cone"},  // 楕円放物面, 双極放物面,楕円錐面
        {QTYPE::ELLIPSOID, "ellipsoid"}, {QTYPE::HYPERBOLOID_ONE, "hyperboloid_onesheet"},
        {QTYPE::HYPERBOLOID_TWO, "hyperboloid_twosheet"}                   // 楕円面、 一葉双曲面、二葉双曲面
    };
    auto it = qtmap.find(qtype);
    return (it == qtmap.end()) ? "" : it->second;
}


std::shared_ptr<geom::Surface> geom::Quadric::makeDeepCopy(const std::string &newName) const
{
    return std::make_shared<Quadric>(newName, std::vector<double>{A_, B_, C_, D_, E_, F_, G_, H_, J_, K_});
}


std::string geom::Quadric::toInputString() const
{
    std::stringstream ss;
    ss <<  name()  << " gq" << " " <<  A_ << " " << B_ << " " << C_ << " " << D_
       << " " << E_ << " " << F_ << " " << G_ << " " << H_ << " " << J_ << " " << K_ << " ";
    return ss.str();
}

std::unique_ptr<geom::Surface> geom::Quadric::createReverse() const
{
    // ウラ面の作るときは初期化は手動で実行する。
    // これは固有値計算などを避けるため。標準化行列などは表面裏面同じだから。
//    std::unique_ptr<Surface> rq(new Quadric(Surface::reverseName(name_), parameters(), true));
    std::unique_ptr<Quadric> rq(new Quadric(Surface::reverseName(name_), parameters(), false));
    rq->qtype_ = this->qtype_;
    rq->params_ = this->params_;
    rq->realToNormalMatrix_ = this->realToNormalMatrix_;
    rq->isInverted_ = this->isInverted_;
    assert(rq->qtype_ != QTYPE::UNDEFINED);
    mDebug() << "GQ rsurface" << rq->name_ << "is" << QtypeToStr(rq->qtype_);
    rq->boundingPlaneVectors_ = rq->boundingPlanes();

    rq->setID(ID_*-1);
    return rq;
}

std::string geom::Quadric::toString() const
{
    std::stringstream ss;
    ss << Surface::toString() << ", A=" << A_ << ", B=" << B_ << ", C=" << C_ << ", D=" << D_ << ", E="
       << E_ << ", F=" << F_ << ", G=" << G_ << ", H=" << H_ << ", J=" << J_ << ", K=" << K_;
    return ss.str();
}

void geom::Quadric::transform(const math::Matrix<4> &matrix)
{
    Surface::transform(matrix);  // Surface::transformはBoundingSurfacesをtransformする。
    /*
     * 新たなtransform実装ではメンバ変数で変換行列を持つのではなく、
     * 直接陰関数の係数を変更する。
     */
    double a11 = matrix(0,0), a12 = matrix(0,1), a13 = matrix(0,2);
    double a21 = matrix(1,0), a22 = matrix(1,1), a23 = matrix(1,2);
    double a31 = matrix(2,0), a32 = matrix(2,1), a33 = matrix(2,2);
    double ll1 = matrix(3,0), ll2 = matrix(3,1), ll3 = matrix(3,2);
    double L1 = ll1*a11 + ll2*a12 + ll3*a13;
    double L2 = ll1*a21 + ll2*a22 + ll3*a23;
    double L3 = ll1*a31 + ll2*a32 + ll3*a33;

    // nA means "new A"
    double nA = a11*a11*A_ + a21*a21*B_ + a31*a31*C_ + a11*a21*D_ + a21*a31*E_ + a11*a31*F_;
    double nB = a12*a12*A_ + a22*a22*B_ + a32*a32*C_ + a12*a22*D_ + a22*a32*E_ + a12*a32*F_;
    double nC = a13*a13*A_ + a23*a23*B_ + a33*a33*C_ + a13*a23*D_ + a23*a33*E_ + a13*a33*F_;
    double nD = 2*a11*a12*A_ + 2*a21*a22*B_ + 2*a31*a32*C_
        + a11*a22*D_ + a12*a21*D_ + a21*a32*E_ + a22*a31*E_ + a11*a32*F_ + a12*a31*F_;
    double nE = 2*a12*a13*A_ + 2*a22*a23*B_ + 2*a32*a33*C_
        + a12*a23*D_ + a13*a22*D_ + a22*a33*E_ + a23*a32*E_ + a12*a33*F_ + a13*a32*F_;
    double nF = 2*a11*a13*A_ + 2*a21*a23*B_ + 2*a31*a33*C_
        + a11*a23*D_ + a13*a21*D_ + a21*a33*E_ + a23*a31*E_ + a11*a33*F_ + a13*a31*F_;
    double nG = -2*L1*a11*A_ -2*L2*a21*B_ -2*L3*a31*C_
        - L1*a21*D_ -L2*a11*D_ -L2*a31*E_ -L3*a21*E_ -L1*a31*F_ - L3*a11*F_
        + a11*G_ + a21*H_ + a31*J_;
    double nH = -2*L1*a12*A_ -2*L2*a22*B_ -2*L3*a32*C_
        -L1*a22*D_ -L2*a12*D_-L2*a32*E_ -L3*a22*E_ -L1*a32*F_-L3*a12*F_
        +a12*G_ + a22*H_ + a32*J_;
    double nJ = -2*L1*a13*A_ -2*L2*a23*B_ -2*L3*a33*C_
        -L1*a23*D_ -L2*a13*D_ -L2*a33*E_ -L3*a23*E_ -L1*a33*F_ -L3*a13*F_
        +a13*G_ +a23*H_ + a33*J_;
    double nK = L1*L1*A_ + L2*L2*B_ + L3*L3*C_
        + L1*L2*D_ + L2*L3*E_ + L1*L3*F_
        -L1*G_ -L2*H_ -L3*J_ + K_;
    A_ = nA;
    B_ = nB;
    C_ = nC;
    D_ = nD;
    E_ = nE;
    F_ = nF;
    G_ = nG;
    H_ = nH;
    J_ = nJ;
    K_ = nK;
    bb_.transform(matrix);
    // ここのmatrixは実空間のsurfaceを変換する行列だからl、逆行列を先に作用させることになる。
   realToNormalMatrix_ = math::inverseAffineMatrix(matrix)*realToNormalMatrix_;
}

bool geom::Quadric::isForward(const math::Point &p) const
{
    const double x = p.x(), y = p.y(), z = p.z();
    return (reversed_) ?  A_*x*x + B_*y*y + C_*z*z + D_*x*y + E_*y*z + F_*z*x + G_*x + H_*y + J_*z + K_ < 0
                        : A_*x*x + B_*y*y + C_*z*z + D_*x*y + E_*y*z + F_*z*x + G_*x + H_*y + J_*z + K_ >= 0;

}

const math::Vector<3> geom::Quadric::normal(const math::Point &pt) const
{
    double x = pt.x(), y=pt.y(), z=pt.z();
    auto n = math::Vector<3> {
      2*A_*x + D_*y + F_*z + G_,
      2*B_*y + D_*x + E_*z + H_,
      2*C_*z + E_*y + F_*x + J_
    };
    return reversed_ ? -n : n;
}

geom::Track geom::Quadric::getTrack(const math::Point &pt, const geom::Surface::Vec3 &direction) const
{
    assert(!direction.isZero());
    auto t = getIntersectionParams(pt, direction.normalized());
//    mDebug() << "t===" << t;
    if(t.empty()) {
        return (isForward(pt)) ? Track::createInfinity(pt, direction) : Track();
    } else if(t.size() == 1) {
        auto n = normal(pt + t[0]*direction);
        if (math::dotProd(n, direction) > 0) {
            return Track(pt, direction, Track::Segment(t[0], +math::MAX_LENGTH, Track::INVALID_ID));
        } else {
            return Track(pt, direction, Track::Segment(-math::MAX_LENGTH, t[0], ID_));
        }
    } else {
        /*
         * 問題はここ。
         *  楕円、楕円柱面、一葉双極面等はreveresed_なら連続セグメント一つ、!reversed_なら半無限セグメント二つ
         * で確定するが、2葉曲面や双曲放物面等はそれほど簡単には決まらない。
         * なので、1点目のnormalを使う
         */

        // 円錐頂点交差の場合normalがゼロベクトルになり得るから場合分けが必要かと思ったが、
        // よく考えるとGQは２葉円錐しか作らないから頂点は交点として処理する必要がない。
        // (getIntersectionParamsの方で棄却している)
        auto n = normal(pt + t[0]*direction);
        if(math::dotProd(n, direction) > 0) {
            return Track(pt, direction, Track::Segment(t[0], t[1],  ID_));
        } else {
            return Track(pt, direction, Track::segvec_type{
                             Track::Segment(-math::MAX_LENGTH, t[0], ID_),
                             Track::Segment(t[1], math::MAX_LENGTH,  Track::INVALID_ID)});
        }
    }
}

geom::BoundingBox geom::Quadric::generateBoundingBox() const { return bb_;}


std::vector<double> geom::Quadric::getIntersectionParams(const math::Point &pt, const geom::Surface::Vec3 &dir) const
{
    assert(dir.isUnit());

    double d1 = dir.x();
    double d2 = dir.y();
    double d3 = dir.z();
    double x = pt.x();
    double y = pt.y();
    double z = pt.z();

    double c2 = C_*d3*d3  + E_*d2*d3 + F_*d1*d3 + B_*d2*d2  + D_*d1*d2 + A_*d1*d1;
    double c1 = 2*C_*d3*z + E_*d2*z + F_*d1*z + E_*d3*y + 2*B_*d2*y + D_*d1*y + F_*d3*x + D_*d2*x + 2*A_*d1*x + J_*d3 + H_*d2 + G_*d1;
    double c0 = A_*x*x + B_*y*y + C_*z*z + D_*x*y + E_*y*z + F_*x*z + G_*x + H_*y + J_*z + K_;

    if(!utils::isSameDouble(c2, 0)) {
        // GQの作る円錐は必ず２葉なので、頂点が交点になった場合は無視して良い。
        // 故に重解は常に無視して良い。
        auto t = math::solve2ndR(c2, c1, c0, false);
        if(t.size() == 2 && t[0] > t[1]) std::swap(t[0], t[1]);
        return t;

    } else if(!utils::isSameDouble(c1, 0))  {
        return std::vector<double>{-c0/c1};
    } else {
        return std::vector<double>();
    }
}


math::Point geom::Quadric::getIntersection(const math::Point &point, const math::Vector<3> &direction) const
{
    assert(direction.isUnit());
    auto t = getIntersectionParams(point, direction);
    if(t.empty()) {
        return math::Point::INVALID_VECTOR();
    } else if(t.size() == 1) {  // )
        // オモテ面ならt=0あり、ウラ面なら無し
        return (t[0] > 0 || (!reversed_ && t[0] == 0)) ? point + t[0]*direction : math::Point::INVALID_VECTOR();
    } else if(t.size() == 2) {
        if(t[0] > 0 || (!reversed_ && t[0] == 0)) {
            return point + t[0]*direction;
        } else if (t[1] > 0 || (!reversed_ && t[1] == 0)) {
            return point + t[1]*direction;
        } else {
            return math::Point::INVALID_VECTOR();
        }
    } else {
        return math::Point::INVALID_VECTOR();
    }

//    // 旧実装
//    math::Point p = point;
//    math::Vector<3> d = direction;

//    double d1 = d.x();
//    double d2 = d.y();
//    double d3 = d.z();
//    double x = p.x();
//    double y = p.y();
//    double z = p.z();

//    double c2 = C_*d3*d3  + E_*d2*d3 + F_*d1*d3 + B_*d2*d2  + D_*d1*d2 + A_*d1*d1;
//    double c1 = 2*C_*d3*z + E_*d2*z + F_*d1*z + E_*d3*y + 2*B_*d2*y + D_*d1*y + F_*d3*x + D_*d2*x + 2*A_*d1*x + J_*d3 + H_*d2 + G_*d1;
//    double c0 = A_*x*x + B_*y*y + C_*z*z + D_*x*y + E_*y*z + F_*x*z + G_*x + H_*y + J_*z + K_;

//    double disc = c1*c1 - 4*c2*c0;  // discriminant

//    //mDebug() << "discriminant ==== " << disc;
//    // 解なしあるいは接している場合は交点なしを返す
//    if(disc <= 0) return math::Point::INVALID_VECTOR();

//    // c2が0なら解は1つ
//    if(utils::isSameDouble(c2, 0)) {
//        double t = -c0/c1;
//        if(t < 0)  {
//            return math::Point::INVALID_VECTOR();
//        } else {
//            return  p + t*d;
//        }
//    }
//    double t1 = 0.5*(-c1 + std::sqrt(disc))/c2;
//    double t2 = 0.5*(-c1 - std::sqrt(disc))/c2;

//    double large, small;
//    if(t1 < t2) {
//        large = t2;
//        small = t1;
//    } else {
//        large = t1;
//        small = t2;
//    }

//    //mDebug()<< "c2, c1, c0=" << c2 << c1 << c0;
//    // 最も進行方向先の方の解がマイナスなら2つの回はどちらも後方なので交点なし
//    if(large < 0) return math::Point::INVALID_VECTOR();

//    // あとは前方の近い方を選択する。
//    math::Point retpos = (small > 0) ? p + small*d : p + large*d;
//    return retpos;
}





std::unique_ptr<geom::Quadric>
geom::Quadric::createQuadric(const std::string &name,
							 const std::vector<double> &params,
                             const std::shared_ptr<math::Matrix<4>> &trMatrix,
                             geom::Quadric::MNEMONIC_TYPE type,
							 bool warnPhitsCompat)
{
    using Mat4 = math::Matrix<4>;
	(void) warnPhitsCompat;
    std::shared_ptr<Mat4> matrix;
	std::vector<double> args(10);
	switch(type) {
    case Quadric::MNEMONIC_TYPE::SQ:
		Surface::CheckParamSize(10, "SQ", params);
		args.at(0) = params.at(0);
		args.at(1) = params.at(1);
		args.at(2) = params.at(2);
		args.at(3) = 0;
		args.at(4) = 0;
		args.at(5) = 0;
		args.at(6) = 2*params.at(3);
		args.at(7) = 2*params.at(4);
		args.at(8) = 2*params.at(5);
		args.at(9) = params.at(6);
        if(!trMatrix) {
            matrix = std::make_shared<Mat4> (math::Matrix<4> {
			    1, 0, 0, 0,
			    0, 1, 0, 0,
			    0, 0, 1, 0,
			    params.at(7), params.at(8), params.at(9), 1
            } * math::Matrix<4>::IDENTITY());

		} else {
            matrix = std::make_shared<Mat4>(math::Matrix<4> {
			    1, 0, 0, 0,
			    0, 1, 0, 0,
			    0, 0, 1, 0,
			    params.at(7), params.at(8), params.at(9), 1
            }* (*trMatrix.get()));
		}
		break;

    case Quadric::MNEMONIC_TYPE::GQ:
		Surface::CheckParamSize(10, "GQ", params);
		args = params;
        matrix = trMatrix;
		break;
	}

	std::unique_ptr<Quadric> quad(new Quadric(name, args));
    if(matrix) {
        quad->transform(*matrix.get());
    }
    return quad;
}

#ifdef ENABLE_GUI
#include <vtkQuadric.h>
#include <vtkTransform.h>
vtkSmartPointer<vtkImplicitFunction> geom::Quadric::generateImplicitFunction() const
{
	auto quadric = vtkSmartPointer<vtkQuadric>::New();
	quadric->SetCoefficients(A_, B_, C_, D_, E_, F_, G_, H_, J_, K_);

//	auto trf = vtkSmartPointer<vtkTransform>::New();
//	// vtkMatrixは並びはrow-majorだが、vectorを縦ベクトルとして
//	// Matrixを左から掛けるようになっている。故に転置する必要がある。
//	auto vtkMatrix = vtkSmartPointer<vtkMatrix4x4>::New();
//	for(int j = 0; j < 4; ++j) {
//		for(int i = 0; i < 4; ++i) {
//            vtkMatrix->SetElement(i, j, (*matrix_)(static_cast<size_t>(j), static_cast<size_t>(i)));
//		}
//	}
//	trf->SetMatrix(vtkMatrix);
//	quadric->SetTransform(trf);
	// vtkでのquadricは法線の向きは同じ
	if(reversed_) {
		return quadric;
	} else {
		return Surface::getVtkCompliment(quadric);
	}
}
#endif
