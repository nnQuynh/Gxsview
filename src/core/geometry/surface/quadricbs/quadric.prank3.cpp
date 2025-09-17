/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "quadric.prank3.hpp"

#include "core/geometry/surface/plane.hpp"
#include "core/geometry/cell/boundingbox.hpp"

#include "quadricbs_utils.hpp"


/*!
 * \brief CalcBoundingPlaneVectors_rank3 主要部ランクが3の場合の内包面セットを計算する。
 * \param [in] name 面の(ユーザー定義)名前
 * \param [in] rankPrincipal 主要部のランク
 * \param [in] translation 実空間→標準化空間への並進ベクトル
 * \param [in] rotation 実空間→標準化空間への回転行列(対角化行列)
 * \param [in] eigenValues 主要部の固有値
 * \param [in] d 二次形式の行列式/主要部の行列式 比
 * \param [out] boundingPlaneVecs 内包面セット
 * \param [out] bb 単一面から生成されるboundingbox
 * \param [out] 実空間から標準化空間へのアフィン変換行列
 */
void CalcBoundingPlaneVectors_principalRank3(
        const std::string &name_,  //
        bool isInside,
        int rankMatrix,
        const math::Vector<3> &translation,
        const math::Matrix<3> &rotation,
        std::vector<double> eigenValues,
        double d, geom::Quadric::QTYPE &qtype,
        math::Matrix<4> &realToNormMatrix,
        std::vector<double> &params,
        std::vector<std::vector<std::shared_ptr<geom::Plane>>> &boundingPlaneVecs,
        geom::BoundingBox & bb)
{
    using PlanePtr = std::shared_ptr<geom::Plane>;
    using Vec3 = math::Vector<3>;
    using namespace geom;
    auto IsNonzeroPositive = [](double val) {return val > math::EPS;};

    mDebug() << "\n### Caltulation bounding planes for surface ===" << name_;
    // 標準化空間→実空間へのアフィン変換行列normToRealMatrixを作成する。
    // これは実空間から標準化空間への変換の逆変換として求める。
    // 実→標準化空間への変換では先に並進をかけてから回転を適用することに注意。
    realToNormMatrix = math::createAffineMatrix(rotation, translation, false);
    mDebug() << "実 → 標への回転" << rotation;
    mDebug() << "実 → 標への並進" << translation;
    mDebug() << "実 → 標への行列" << realToNormMatrix;

    mDebug() << "標 → 実への変換行列===" << math::inverseAffineMatrix(realToNormMatrix);
    mDebug() << "固有値===" << eigenValues;
    mDebug() << "d===" << d;
    mDebug() << "引数のisInside ===" <<  isInside;

    if(rankMatrix == 4) {  //空集合、楕円、一葉、二葉双曲面
        /*
         * A, A~にランク落ちがないので
         * 二次形式： λx^2 + μy^2 + νz^2 + |~A|/|A| と標準化される。
         * 並進ベクトル： -1*A^-1(l,m,n)
         */
        // rank2 == 4 ならgqMatrixはフルランクなのでd != 0
        // わかりやすいようにdが-1になるように係数を規格化する。
        // この時元のd > 0 なら負の定数で規格化することになるので内外が逆転する。
        if(d > 0) isInside = !isInside;

        std::vector<double> coeffA{-1*eigenValues.at(0)/d, -1*eigenValues.at(1)/d, -1*eigenValues.at(2)/d};
        d = -1; // -1*d/d = -1

        // この規格化では内外が反転する可能性があるが、形状は変化しない(affine行列も変化しない)
        mDebug() << "#### 以後 d=-1へ規格化";
        mDebug() << "d=-1へ規格化後の二次形式="
                 <<   std::to_string(coeffA.at(0)) + "*x'^2 + "
                     + std::to_string(coeffA.at(1)) + "*y'^2 + "
                     + std::to_string(coeffA.at(2)) + "*z'^2 +" << d << "=0";
        mDebug() << "isInside ===" << isInside;
        int numPositiveCoeffA = static_cast<int>(std::count_if(coeffA.cbegin(), coeffA.cend(), IsNonzeroPositive));

        // 以下ではevaluesは降順を前提としているので、dを-1に規格化した後再度sortする必要が有り、
        // かつそれに合うように回転行列も並べ替えなければならない。
        // rotationは列固有ベクトルを並べて作っているので、その順序を変更する。
        // ※並進部分は並べ替えには依存しない！定式化結果を参照。
        std::vector<size_t> indices{0, 1, 2};  // evaluesを降順ソートした時のソート後インデックス
        std::sort(indices.begin(), indices.end(), [&coeffA](size_t i1, size_t i2){return coeffA[i1] > coeffA[i2];});
        std::sort(coeffA.begin(), coeffA.end(), [](double ev1, double ev2){return ev1 > ev2;});
        mDebug() << "indices===" << indices;
        mDebug() << "coeffA===" <<coeffA;
        std::array<math::Vector<3>, 3> colVecs;
        for(size_t i = 0; i < indices.size(); ++i) {
            colVecs.at(i) = rotation.colVector(indices.at(i));
        }
        auto newRot = math::Matrix<3>::fromColVectors({colVecs[0], colVecs[1], colVecs[2]});
        realToNormMatrix = math::createAffineMatrix(newRot, translation, false);
        mDebug() << "### 以後軸交換後";
        mDebug() << "軸交換後 標準化二次形式="
                 <<   std::to_string(coeffA.at(0)) + "*x'^2 + "
                     + std::to_string(coeffA.at(1)) + "*y'^2 + "
                     + std::to_string(coeffA.at(2)) + "*z'^2 +" << d;
        mDebug() << "軸交換後 実→標空間への回転行列 ===" << realToNormMatrix;
        mDebug() << "軸交換後 標→実空間への回転行列 ===" << math::inverseAffineMatrix(realToNormMatrix);


        if(numPositiveCoeffA == 3) {  // 楕円面
            qtype = geom::Quadric::QTYPE::ELLIPSOID;
            // r123はx, y, z方向の半径
            double r1 = 1.0/std::sqrt(coeffA.at(0)), r2 = 1.0/std::sqrt(coeffA.at(1)), r3 = 1.0/std::sqrt(coeffA.at(2));
            params = std::vector<double>{r1, r2, r3};
            if(isInside) {
                // 内側のケース
                bb = geom::BoundingBox(-r1, r1, -r2, r2, -r3, r3);
                boundingPlaneVecs = std::vector<std::vector<PlanePtr>>{
                    std::vector<PlanePtr> {
                        std::make_shared<Plane>("", Vec3{ 1,  0,  0}, -r1),
                        std::make_shared<Plane>("", Vec3{-1,  0,  0}, -r1),
                        std::make_shared<Plane>("", Vec3{ 0,  1,  0}, -r2),
                        std::make_shared<Plane>("", Vec3{ 0, -1,  0}, -r2),
                        std::make_shared<Plane>("", Vec3{ 0,  0,  1}, -r3),
                        std::make_shared<Plane>("", Vec3{ 0,  0, -1}, -r3)
                    }
                };
            } else {
                // 外側のケース
                bb = BoundingBox::universalBox();
                // この時はbounding面は内接面で x=a/√3， y=b/√3 ...の時体積最大となる。
                double rt3inv = 1.0/std::sqrt(3.0);
                boundingPlaneVecs
                    = std::vector<std::vector<PlanePtr>>{
                          std::vector<PlanePtr>{std::make_shared<Plane>("", Vec3{ 1,  0,  0}, r1*rt3inv)},
                          std::vector<PlanePtr>{std::make_shared<Plane>("", Vec3{-1,  0,  0}, r1*rt3inv)},
                          std::vector<PlanePtr>{std::make_shared<Plane>("", Vec3{ 0,  1,  0}, r2*rt3inv)},
                          std::vector<PlanePtr>{std::make_shared<Plane>("", Vec3{ 0, -1,  0}, r2*rt3inv)},
                          std::vector<PlanePtr>{std::make_shared<Plane>("", Vec3{ 0,  0,  1}, r3*rt3inv)},
                          std::vector<PlanePtr>{std::make_shared<Plane>("", Vec3{ 0,  0, -1}, r3*rt3inv)},
                      };
            }
            // Ellipsoid終わり。

        } else if (numPositiveCoeffA == 2) {  // 一葉双曲面
            qtype = geom::Quadric::QTYPE::HYPERBOLOID_ONE;
            mDebug() << name_ << "は一葉双曲面";
            // lamb, mu, nuは非負、定数項は-1に規格化済みなので
            // 陰関数は λx^2 + μy^2 -νz^2 -1 = 0
            double lamb = coeffA.at(0), mu = coeffA.at(1), nu = -1*coeffA.at(2);
            assert(lamb > 0 && mu > 0 && nu > 0);
            mDebug() << "lambda, mu, nu ===" << lamb << mu << nu;
            params = std::vector<double>{lamb, mu, nu};
            if(isInside) {
                double cx = 1.0/std::sqrt(lamb);  // xz平面でのz=0でのx座標
                double cy = 1.0/std::sqrt(mu);  // yz平面での焦点のy座標
                mDebug() << "cx===" << cx << ", cy ===" << cy;
                boundingPlaneVecs =
                    std::vector<std::vector<PlanePtr>>{
                        // plus part
                        std::vector<PlanePtr> {
                            std::make_shared<Plane>("", Vec3{0, 0, 1}, math::Point{0, 0, 0}, false),
                            std::make_shared<Plane>("", Vec3{ std::sqrt(lamb), 0, std::sqrt(nu)}, math::Point{-cx, 0, 0}, false),
                            std::make_shared<Plane>("", Vec3{-std::sqrt(lamb), 0, std::sqrt(nu)}, math::Point{ cx, 0, 0}, false),
                            std::make_shared<Plane>("", Vec3{0,  std::sqrt(mu), std::sqrt(nu)}, math::Point{0, -cy, 0}, false),
                            std::make_shared<Plane>("", Vec3{0, -std::sqrt(mu), std::sqrt(nu)}, math::Point{0,  cy, 0}, false)
                        },
                        // minus part
                        std::vector<PlanePtr> {
                            std::make_shared<Plane>("", Vec3{0, 0, -1}, math::Point{0, 0, 0}, false),
                            std::make_shared<Plane>("", Vec3{-std::sqrt(lamb), 0, -std::sqrt(nu)}, math::Point{cx, 0, 0}, false),
                            std::make_shared<Plane>("", Vec3{ std::sqrt(lamb), 0, -std::sqrt(nu)}, math::Point{-cx, 0, 0}, false),
                            std::make_shared<Plane>("", Vec3{0, -std::sqrt(mu), -std::sqrt(nu)}, math::Point{0, cy, 0}, false),
                            std::make_shared<Plane>("", Vec3{0,  std::sqrt(mu), -std::sqrt(nu)}, math::Point{0, -cy, 0}, false),
                        }
                    };
                // 一葉双曲面内側終わり。
            } else {
                // 外側に対しては z=0での楕円(λx^2 + μy^2 - d = 0)の内接四角形の各面に対応した面を返す。
                double r1 = 1.0/std::sqrt(lamb), r2 = 1.0/std::sqrt(mu);
                boundingPlaneVecs
                    = std::vector<std::vector<PlanePtr>>{
                          std::vector<PlanePtr>{std::make_shared<Plane>("", Vec3{ 1,  0,  0}, r1, false)},
                          std::vector<PlanePtr>{std::make_shared<Plane>("", Vec3{-1,  0,  0}, r1, false)},
                          std::vector<PlanePtr>{std::make_shared<Plane>("", Vec3{ 0,  1,  0}, r2, false)},
                          std::vector<PlanePtr>{std::make_shared<Plane>("", Vec3{ 0, -1,  0}, r2, false)},
                      };
                // 一葉双曲面外側終わり。
            }
            // 一葉双曲面終わり。


        } else if (numPositiveCoeffA == 1) {  // 二葉双曲面
            qtype = geom::Quadric::QTYPE::HYPERBOLOID_TWO;
            mDebug() << name_ << "は二葉双曲面 " << (isInside ? "内側": "外側")<< "eigenvalues ===" << coeffA;
            double lamb = coeffA.at(0), mu = -1*coeffA.at(1), nu = -1*coeffA.at(2);
            params = std::vector<double>{lamb, mu, nu};
            mDebug() << "lambda, mu, nu ===" << lamb << mu << nu;
            assert(lamb > 0 && mu > 0 && nu > 0);
            // 標準化陰関数は λx^2 - μy^2 - νz^2 = 1
            // 二葉双曲面は外側の方が比較的閉じている(一葉双曲面の逆)
            const double rootLambInv = std::sqrt(1.0/lamb), rootMuInv = std::sqrt(1.0/mu), rootNuInv = std::sqrt(1.0/nu);
            if(isInside) {
//                boundingPlaneVecs = bsutils::WHOLESPACE();
                // 2葉双曲面を外側を内包?できる平面セットは漸近線を使えば定義できる。一応
                // あまり意味があるとも思えないが(BB計算時間が伸びる割にBBを小さくできるない。多分)
                math::Point focusXy = math::Point{std::sqrt(1.0/lamb + 1.0/mu), 0, 0}; // 標準化xy平面での正の側の焦点
                math::Point focusXz = math::Point{std::sqrt(1.0/lamb + 1.0/nu), 0, 0}; // 標準化xz平面での正の側の焦点
//                mDebug() << "focusXy, focusXz=====" << focusXy << focusXz;
                boundingPlaneVecs = std::vector<std::vector<PlanePtr>>
                {
                    std::vector<PlanePtr> {
                        std::make_shared<Plane>("1", Vec3{-rootMuInv, +rootLambInv, 0}, focusXy, false),
                        std::make_shared<Plane>("xp", Vec3{1,0,0}, Vec3::ORIGIN(), false),
                    },
                    std::vector<PlanePtr> {
                        std::make_shared<Plane>("2", Vec3{-rootMuInv, -rootLambInv, 0}, focusXy, false),
                        std::make_shared<Plane>("xp", Vec3{1,0,0}, Vec3::ORIGIN(), false),
                    },
                    std::vector<PlanePtr> {
                        std::make_shared<Plane>("3", Vec3{-rootMuInv, 0, +rootLambInv}, focusXz, false),
                        std::make_shared<Plane>("xp", Vec3{1,0,0}, Vec3::ORIGIN(), false),
                    },
                    std::vector<PlanePtr> {
                        std::make_shared<Plane>("4", Vec3{-rootMuInv, 0, -rootLambInv}, focusXz, false),
                        std::make_shared<Plane>("xp", Vec3{1,0,0}, Vec3::ORIGIN(), false),
                    },

                    std::vector<PlanePtr> {
                        std::make_shared<Plane>("5", Vec3{+rootMuInv, +rootLambInv, 0}, -focusXy, false),
                        std::make_shared<Plane>("xm", Vec3{-1,0,0}, Vec3::ORIGIN(), false),
                    },
                    std::vector<PlanePtr> {
                        std::make_shared<Plane>("6", Vec3{+rootMuInv, -rootLambInv, 0}, -focusXy, false),
                        std::make_shared<Plane>("xm", Vec3{-1,0,0}, Vec3::ORIGIN(), false)
                    },
                    std::vector<PlanePtr> {
                        std::make_shared<Plane>("7", Vec3{+rootMuInv, 0, +rootLambInv}, -focusXz, false),
                        std::make_shared<Plane>("xm", Vec3{-1,0,0}, Vec3::ORIGIN(), false),
                    },
                    std::vector<PlanePtr> {
                        std::make_shared<Plane>("8", Vec3{+rootMuInv, 0, -rootLambInv}, -focusXz, false),
                        std::make_shared<Plane>("xm", Vec3{-1,0,0}, Vec3::ORIGIN(), false),
                    },
                };
                // 2葉双曲面内側終わり
            } else {
                // 漸近線sqrt(1/mu)*X + sqrt(1/lamb)*Y = 0 (xy平面) で切り取る。
                double xdist = std::sqrt(1.0/lamb);
//                xdist = 0;
                boundingPlaneVecs = std::vector<std::vector<PlanePtr>>{
                    std::vector<PlanePtr> {
                        std::make_shared<Plane>("", Vec3{+rootMuInv, -rootLambInv, 0}, Vec3::ORIGIN(), false),
                        std::make_shared<Plane>("", Vec3{+rootMuInv, +rootLambInv, 0}, Vec3::ORIGIN(), false),
                        std::make_shared<Plane>("", Vec3{+rootNuInv, 0, -rootLambInv}, Vec3::ORIGIN(), false),
                        std::make_shared<Plane>("", Vec3{+rootNuInv, 0, +rootLambInv}, Vec3::ORIGIN(), false),
                        std::make_shared<Plane>("", Vec3{1,  0,  0}, math::Point{xdist,0,0}, false),
                    },
                    std::vector<PlanePtr> {
                        std::make_shared<Plane>("", Vec3{-rootMuInv, -rootLambInv, 0}, Vec3::ORIGIN(), false),
                        std::make_shared<Plane>("", Vec3{-rootMuInv, +rootLambInv, 0}, Vec3::ORIGIN(), false),
                        std::make_shared<Plane>("", Vec3{-rootNuInv, 0, -rootLambInv}, Vec3::ORIGIN(), false),
                        std::make_shared<Plane>("", Vec3{-rootNuInv, 0, +rootLambInv}, Vec3::ORIGIN(), false),
                        std::make_shared<Plane>("", Vec3{-1,  0,  0}, math::Point{xdist,0,0}, false),
                   }
                };
                // 二葉双曲面外側終わり
            }
            // 二葉双曲面終わり。

        } else if (numPositiveCoeffA == 0) {  // 空集合
            qtype = geom::Quadric::QTYPE::EMPTY_SET;
            // 空集合
            bsutils::WarnEmpty(name_, 3, rankMatrix, numPositiveCoeffA);
        }

    } else if(rankMatrix == 3) {  // 点、楕円錐面
        //        mDebug() << "標準化二次形式="
        //                 << std::to_string(eigenValues.at(0)) + "*x'^2 + "
        //                 << std::to_string(eigenValues.at(1)) + "*y'^2 + "
        //                 << std::to_string(eigenValues.at(2)) + "*z'^2 =" << 0;
        int numPositiveValues = static_cast<int>(std::count_if(eigenValues.cbegin(), eigenValues.cend(), IsNonzeroPositive));
        // ここでnumPositiveValuesが3か0になったらになったらx=y=z=0の一点になる。
        if(numPositiveValues == 3 || numPositiveValues == 0) {
            qtype = geom::Quadric::QTYPE::POINT;
            // 空集合というか1点なのでboundingPlaneVectorsは空
            bsutils::WarnEmpty(name_, 3, rankMatrix, numPositiveValues);
        } else if(numPositiveValues == 2 || numPositiveValues == 1) {
            qtype = geom::Quadric::QTYPE::ELLIPTICAL_CONE;
            mDebug() << name_ << "は楕円錐面" << (isInside ? "内側" : "外側");

            // numPositiveValuesが1ならばx'の係数がev1 >0、y'z'の係数が負(0 > ev2 > ev3)なので、x'を軸とする楕円錐となっている。
            // 故に軸がz'方向に来てかつx'の係数が最も大きくなるように回転をかけ、最終的に
            // x'の係数が正かつ最大となるようにする
            // 要するにy'軸周り90度回転してx'とz'を入れ替えれば良い。xyzすべての方向で偶関数なのでこの際正負の方向は問題にならない。
            if(numPositiveValues == 1) {
                auto rot90 = math::generateRotationMatrix2(math::Vector<3>{0, 1, 0}, 0.5*math::PI);
                realToNormMatrix = math::createAffineMatrix(rotation*rot90, translation, false);

                for(auto &evalue: eigenValues) evalue *= -1;
                isInside = !isInside;
                std::swap(eigenValues.at(0), eigenValues.at(2));
                mDebug() << "再標準化二次形式="
                         << std::to_string(eigenValues.at(0)) + "*x'^2 + "
                         << std::to_string(eigenValues.at(1)) + "*y'^2 + "
                         << std::to_string(eigenValues.at(2)) + "*z'^2 +" << 0;
            }
            /*
             *  楕円錐面
             * 長軸がx'方向、短軸がy', 円錐軸がz'方以降の楕円錐
             */
            params = std::vector<double>{eigenValues.at(0), eigenValues.at(1), -eigenValues.at(2)};
            double cx = std::sqrt(eigenValues.at(0)), cy =std::sqrt(eigenValues.at(1)), cz = std::sqrt(-eigenValues.at(2));

            if(isInside) {
                // 内側
                boundingPlaneVecs = std::vector<std::vector<PlanePtr>>{
                    std::vector<PlanePtr> {
                        std::make_shared<Plane>("", Vec3{-cx,  0,  cz}, 0, false),
                        std::make_shared<Plane>("", Vec3{ cx,  0,  cz}, 0, false),
                        std::make_shared<Plane>("", Vec3{  0, -cy, cz}, 0, false),
                        std::make_shared<Plane>("", Vec3{  0,  cy, cz}, 0, false),
                        std::make_shared<Plane>("", Vec3{  0,   0,  1}, 0, false),
                    },
                    std::vector<PlanePtr> {
                        std::make_shared<Plane>("", Vec3{-cx,   0, -cz}, 0, false),
                        std::make_shared<Plane>("", Vec3{ cx,   0, -cz}, 0, false),
                        std::make_shared<Plane>("", Vec3{  0, -cy, -cz}, 0, false),
                        std::make_shared<Plane>("", Vec3{  0,  cy, -cz}, 0, false),
                        std::make_shared<Plane>("", Vec3{  0,   0,  -1}, 0, false),
                    }};
            } else {
                // outside
                double lambSq = sqrt(eigenValues.at(0)), muSq =std::sqrt(eigenValues.at(1)), nuSq = std::sqrt(-eigenValues.at(2));
                using Pt = math::Point;
                using VecVecPtr = std::vector<std::vector<PlanePtr>>;
                Pt ORG{0,0, +0.001};
                Pt zpxp{nuSq/lambSq, 0,  1}, zpxm{-nuSq/lambSq, 0,  1}, zpyp{0, nuSq/muSq,  1}, zpym{0, -nuSq/muSq,  1};
                Pt zmxp{nuSq/lambSq, 0, -1}, zmxm{-nuSq/lambSq, 0, -1}, zmyp{0, nuSq/muSq, -1}, zmym{0, -nuSq/muSq, -1};
                const double sq2 = std::sqrt(2.0);
//                mDebug() << "lamSq, muSq,nuSq ======" << lambSq << muSq << nuSq;
                boundingPlaneVecs = VecVecPtr {
                        std::vector<PlanePtr> {// X+Z+
                        std::make_shared<Plane>("ppx", Vec3{ +sq2*lambSq/nuSq, 0, -1}, 0, false),
                        std::make_shared<Plane>("ppz", Vec3{  0,   0,  1}, 0, false),
            },
                        std::vector<PlanePtr> {// X-Z+
                        std::make_shared<Plane>("mpx", Vec3{ -sq2*lambSq/nuSq, 0, -1}, 0, false),
                        std::make_shared<Plane>("ppz", Vec3{  0,   0,  1}, 0, false),
            },
                        std::vector<PlanePtr> {// Y+Z+
                        std::make_shared<Plane>("ppy", Vec3{  0, +sq2*muSq/nuSq, -1}, 0, false),
                        std::make_shared<Plane>("ppz", Vec3{  0,   0,  1}, 0, false),
            },
                        std::vector<PlanePtr> {// Y-Z+
                        std::make_shared<Plane>("mpy", Vec3{  0, -sq2*muSq/nuSq, -1}, 0, false),
                        std::make_shared<Plane>("ppz", Vec3{  0,   0,  1}, 0, false),
            },

                        std::vector<PlanePtr> {// X+Z-
                        std::make_shared<Plane>("pmx", Vec3{ +sq2*lambSq/nuSq, 0, 1}, 0, false),
                        std::make_shared<Plane>("pmz", Vec3{  0,   0,  -1}, 0, false),
            },
                        std::vector<PlanePtr> {// X-Z-
                        std::make_shared<Plane>("mmx", Vec3{ -sq2*lambSq/nuSq, 0, 1}, 0, false),
                        std::make_shared<Plane>("pmz", Vec3{  0,   0,  -1}, 0, false),
            },
                        std::vector<PlanePtr> {// Y+Z-
                        std::make_shared<Plane>("pmy", Vec3{0, +sq2*muSq/nuSq, 1}, 0, false),
                        std::make_shared<Plane>("pmz", Vec3{  0,   0,  -1}, 0, false),
            },
                        std::vector<PlanePtr> {// Y-Z-
                        std::make_shared<Plane>("mmy", Vec3{0, -sq2*muSq/nuSq, 1}, 0, false),
                        std::make_shared<Plane>("pmz", Vec3{  0,   0,  -1}, 0, false),
            },
            };
//                // 外側のbouning surfaceはおそらくほぼ意味がないのでとりあえず全空間を内包する平面セットを返す。
//                boundingPlaneVecs = bsutils::WHOLESPACE();
//                bsutils::WarnNoPlane(name_, "inside of elliptic cone(not implemented yet)", 3, rankMatrix, numPositiveValues);
            }
        } else {
            // Num positive values should be 3,2,1,0
            assert(numPositiveValues >=0 && numPositiveValues <= 3);
        }
    }


//    mDebug() << "########標準化空間での boundingSurfaces";
//    for(const auto plvec:boundingPlaneVecs) {
//        mDebug() << "vec===";
//        for(const auto pl: plvec) mDebug() << pl->toString();
//    }

    auto normToRealMatrix = math::inverseAffineMatrix(realToNormMatrix);
//    mDebug() << "### 標準化→実空間 matrix ===" << normToRealMatrix;
    for(auto &planeVector: boundingPlaneVecs) {
        for(auto &plane: planeVector) plane->transform(normToRealMatrix);
    }

//    mDebug() << "########実空間での boundingSurfaces";
//    for(const auto plvec:boundingPlaneVecs) {
//        mDebug() << "vec===";
//        for(const auto pl: plvec) mDebug() << pl->toString();
//    }



    bb.transform(normToRealMatrix);

}

