/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef EQUATIONSOLVER_HPP
#define EQUATIONSOLVER_HPP

#include <algorithm>
#include <cassert>
#include <complex>
#include <stdexcept>
#include <vector>

#include "constants.hpp"
#include "core/utils/message.hpp"

namespace math {

namespace {
const double INV3 = 0.33333333333333333333333;
// 闇雲にiteration増やしたところで精度は改善しない。
constexpr size_t MAX_ITERATION_FOR4th = 5000;
constexpr size_t MAX_OSCILLATION_COUNT = 10;

// ０点を回避した絶対値のlog10
template <class DBLE>
DBLE getLog10(const DBLE num) {return num <= 0 ? 0 : std::log10(std::abs(num));}

}


// 複素数数係数2次方程式を解く。
// c2*x^2 + c1*x + c0 = 0
template <class DBLE>
std::vector<std::complex<DBLE>> solve2ndC(std::complex<DBLE> c2, std::complex<DBLE> c1, std::complex<DBLE> c0, bool acceptDoubleRoot)
{
	using comp_type = std::complex<DBLE>;
    constexpr DBLE half = 0.5;
	// 2次の係数が0なら1次方程式を解く
	if(std::abs(c2) < math::EPS) {
		if(std::abs(c1) < math::EPS) {
			return std::vector<comp_type>();
		} else {
			return std::vector<comp_type>{-c0/c1};
		}
	}

    comp_type discriminant = c1*c1 - (DBLE)(4.0)*c2*c0;
	// 重解
	if(std::abs(discriminant) < math::EPS) {
		if(acceptDoubleRoot) {
            return std::vector<comp_type>{-half*c1/c2};
		} else {
			return std::vector<comp_type>();
		}
	// 2解
	} else {
		// 参考：C言語による最新アルゴリズム辞典 by 奥村晴彦
		// 桁落ち防止のため、一方を直接求めた後、他方は解と係数の関係より求める。
        comp_type solution1 = (c1.real() > 0) ?
                    (-c1 - std::sqrt(discriminant))*half/c2
                                        : (-c1 + std::sqrt(discriminant))*half/c2;
		return std::vector<comp_type>{solution1, c0/(c2*solution1)};
	}
}

// 実数係数2次方程式を(realの範囲で)解く。
template <class DBLE>
std::vector<DBLE> solve2ndR(DBLE c2, DBLE c1, DBLE c0, bool acceptDoubleRoot)
{
    // 2次の係数が0なら1次方程式を解く
    if(std::abs(c2) < math::EPS) {
        if(std::abs(c1) < math::EPS) {
            return std::vector<DBLE>();
        } else {
            return std::vector<DBLE>{-c0/c1};
        }
    }
    
    double discriminant = c1*c1-4*c2*c0;
    // 重解
    if(std::abs(discriminant) < math::EPS) {
        if(acceptDoubleRoot) {
            return std::vector<DBLE>{-0.5*c1/c2};
        } else {
            return std::vector<DBLE>();
        }
        // 虚解
    } else if(discriminant < 0) {
        return std::vector<DBLE>();
        // 実2解
    } else {
        double solution1 = (c1 > 0) ? (-c1 - std::sqrt(discriminant))*0.5/c2
                                    : (-c1 + std::sqrt(discriminant))*0.5/c2;
        return std::vector<DBLE>{solution1, c0/(c2*solution1)};
    }
}


// 4次式の値の計算
template<class DBLE>
constexpr DBLE func4th(DBLE c4, DBLE c3, DBLE c2, DBLE c1, DBLE c0, DBLE x)
{
    return (((c4*x + c3)*x + c2)*x + c1)*x + c0;
}
// 4次式の勾配を計算
template<class DBLE>
constexpr DBLE deriv4th(DBLE c4, DBLE c3, DBLE c2, DBLE c1, DBLE x)
{
    return ((4*c4*x + 3*c3)*x + 2*c2)*x +c1;
//	return 4*c4*x*x*x + 3*c3*x*x* + 2*c2*x + c1;
}

//#define COUT(X) std::cout << std::scientific << std::setprecision(20) << #X << "=" << X << std::endl;

template<class DBLE>
DBLE bisection4th(DBLE c4, DBLE c3, DBLE c2, DBLE c1, DBLE c0, DBLE x1, DBLE x2)
{
    // x1 < x2とする。
    if(x1 > x2) std::swap(x1, x2);
    auto f1 = func4th(c4, c3, c2, c1, c0, x1);
    auto f2 = func4th(c4, c3, c2, c1, c0, x2);
    size_t count = 0;

    assert(f1*f2 < 0);
    DBLE x3;
    DBLE half = 0.5;
    while(std::abs(x1 - x2) > std::numeric_limits<DBLE>::epsilon()*1000) {
        count++;
        x3 = half*(x1 + x2);
        if(func4th(c4, c3, c2, c1, c0, x1)*func4th(c4, c3, c2, c1, c0, x3) < 0) {
            x2 = x3;
        } else {
            x1 = x3;
        }
        if(count >= MAX_ITERATION_FOR4th) return x1;
    }
    return x1;

}


// init初期値をから最近傍の解へと修正する。
template<class DBLE>
DBLE mod4thRbyNewton(DBLE c4, DBLE c3, DBLE c2, DBLE c1, DBLE c0, DBLE initX, DBLE prec)
{
    assert(prec>0);
    // 反復回数の上限を小さめにして,一定回数を超えたら二分法を使うようにすれば良いかもしれない。
    DBLE x = initX, prevX = initX;
    DBLE funcval = func4th(c4, c3, c2, c1, c0, x), grad = deriv4th(c4, c3, c2, c1, x);
    DBLE prevFuncval = funcval;
    size_t count = 0;
    size_t osc_count = 0;

    //    while(std::abs(funcval) > prec) {

    while(true) {
        //        mDebug() <<"x=" << x << "f(x)=" << funcval << "f'(x)=" << grad << "delta=" << -funcval/grad;
//        std::cout << count << ", " << std::scientific << std::setprecision(20) << funcval << std::endl;

        x -= funcval/grad;

        //        if((x - prevX)*(x - prevX) < prec*prec) {
        if(std::abs(x - prevX) < std::numeric_limits<DBLE>::epsilon()*100) {
            // 定常に達した場合は問題ないので警告不要。
            //            mWarning() << "Converged before prec satisfied, cnts=" << count << "coeff="
            //                        << c4 << c3 << c2 << c1 << c0 << "x=" << x << ", init =" << initX << "dx=" << x - prevX
            //                        << "f(x)=" << funcval << "f'(x)=" << grad<< "prec=" << prec;
            return x;

        } else if(++count > MAX_ITERATION_FOR4th) {
            // 反復最大数を超えた場合
            mWarning() << "Reached Max iteration in newton method, " << "count=" << count << "coeffs="
                       << c4 << c3 << c2 << c1 << c0 << "x=" << x << ", init =" << initX << "dx=" << x - prevX
                       << "grad=" << grad << "residual=" << funcval << "prec=" << prec;
            return x;

        } else if(std::abs(grad) < math::EPS)  {
            // 勾配が0になった場合
            mWarning() << "Derivative of quartic equation become 0, coeffs="
                       << c4 << c3 << c2 << c1 << c0 << "x=" << x << ", init =" << initX;
            return x;
        }

        prevFuncval = funcval;
        funcval = func4th(c4, c3, c2, c1, c0, x);

        if(funcval*prevFuncval < 0) ++osc_count;
        if(osc_count > MAX_OSCILLATION_COUNT) return bisection4th(c4, c3, c2, c1, c0, x, prevX);

        grad = deriv4th(c4, c3, c2, c1, x);
        prevX = x;
    }
    return x;
}
#undef COUT

// 実数係数3次方程式を実数の範囲で解く
template<class DBLE>
std::vector<DBLE> solve3rdR(DBLE c3, DBLE c2, DBLE c1, DBLE c0, bool acceptDoubleRoot)
{
//    mDebug() << "solving 3rd order equation, c3=" << c3 << "c2=" << c2 << "c1=" << c1 << "c0=" << c0;
    //係数を修正してからゼロ判定する。
    DBLE lc3 = getLog10(c3), lc2 = getLog10(c2), lc1 = getLog10(c1), lc0 = getLog10(c0);
    DBLE logmax = (std::max)({lc3, lc2, lc1, lc0});
    DBLE logmin = (std::min)({lc3, lc2, lc1, lc0});
    DBLE fac = std::pow(10.0, -0.5*(logmax + logmin));
    c3=c3*fac, c2=c2*fac, c1=c1*fac, c0=c0*fac;
//    mDebug() << "solving 3rd order equation, c3=" << c3 << "c2=" << c2 << "c1=" << c1 << "c0=" << c0;
    // c3が0なら2次式を解く
    if(std::abs(c3) < std::numeric_limits<DBLE>::epsilon()*100) return solve2ndR(c2, c1, c0, acceptDoubleRoot);


	// 以降c3≠0として進める。
	/*
	 * 解の個数は以下の通り
	 * 実解 1個(3重解)
	 * 実解 2個(1+重解)
	 * 実解 3個
	 * 実解 1個 + 複素共役解 2個
	 *
     *  ※重解を持つ場合は解は必ず実数（実解1個か2個） 虚解同士は共役なので等しくならないから
	 */

    // カルダノの公式 (by C言語による最新アルゴリズム辞典 奥村晴彦)
	DBLE a=c3, b=c2, c=c1, d=c0;
	b /= (3*a);
	c /= a;
	d /= a;
	DBLE p = b*b - c/3;
	DBLE q = (b*(c - 2*b*b) - d)/2;
	a = q*q - p*p*p;
	/*
	 * 重解が、重解か共役複素解になるかは数値誤差で変わる。
	 * 微妙に虚部が出てくるという形になる。故に多少の誤差があっても重解として
	 * 処理する。
	 */
//    mDebug() << "avalue=" << a;
	if(std::abs(a) < 100*math::EPS) {
		// 3重解
		if(std::abs(q) < math::EPS) {
			//mDebug() << "3重解=" <<-b;
			return (acceptDoubleRoot) ? std::vector<DBLE> {-b}
									  : std::vector<DBLE>();
		}
        // 1実解、+1実重解
		q = std::pow(q, INV3);
		auto sol1 = 2.0*q - b, sol2 = -q - b;
//		mDebug() << "実解sol1=" << sol1;  //解1
//		mDebug() << "重解sol2=" << sol2;  //重解
		return (acceptDoubleRoot) ? std::vector<DBLE>{sol1, sol2}
								  : std::vector<DBLE>{sol1};
	} else if (a > 0) {
		// 1実解2複素解.→複素解は重解の仲間
        DBLE a3, b3;
		/*
		 * std::powは第一引数が負で、第二引数が整数でない場合は定義域エラーになる。
		 * ので3乗根はニュートン法による数値解 by C言語に寄るアルゴリズム時点 by 奥村晴彦を使う
		 */

        a3 = (q > 0) ? std::cbrt(q + std::sqrt(a)) : std::cbrt(q - std::sqrt(a));
		b3 = p/a3;

        auto sol1 = a3+b3 - b;                         // これがnaiveな実解
        if(std::abs(a3+b3 + b) > std::numeric_limits<DBLE>::epsilon()*100) {
            sol1 = ((a3+b3)*(a3+b3) - b*b)/(a3+b3 + b);  // 桁落ち回避版の解
        }
        sol1 = mod4thRbyNewton<double>(0.0, c3, c2, c1, c0, sol1, std::numeric_limits<DBLE>::epsilon()*1000);
//        mDebug() << "a3,b3, b===" << a3 << b3 << b;
//		auto sol2 = -0.5*(a3 + b3) - b;                // 複素解1の実部
//		auto sol3 = std::abs(a3 - b3)*std::sqrt(3.0)/2;// 複素解2の実部
//		mDebug() << "実解sol1=" << sol1;
//		mDebug() << "複素解実部sol2=" << sol2;
//		mDebug() << "複素解実部sol3=" << sol3;
		return std::vector<DBLE>{sol1};
	} else {
		// 3実解
		a = std::sqrt(p);
		auto t = std::acos(q/(p*a));
		a*= 2;
		auto sol1 = a*cos(t/3) - b;                 //実解1
		auto sol2 = a*cos((t + 2*math::PI)/3) - b;  //実解2
		auto sol3 = a*cos((t + 4*math::PI)/3) - b;  //実解3
		return std::vector<DBLE>{sol1, sol2, sol3};
	}
}



#define COUT(X) std::cout << std::scientific << std::setprecision(20) << #X << "===" << X << std::endl;
// 実数係数4次方程式をrealの範囲で解く
// NOTE 桁落ちによる精度改善が数値計算ハンドブックにある
template <class DBLE>
std::vector<DBLE> solve4thR(DBLE c4, DBLE c3, DBLE c2, DBLE c1, DBLE c0, bool acceptDoubleRoot)
{
//    mDebug() << "c4=" << c4 << ", c3=" << c3 << ", c2=" << c2 << ", c1=" << c1 << ", c0=" << c0;
//    COUT(c4);
//    COUT(c3);
//    COUT(c2);
//    COUT(c1);
//    COUT(c0);
    DBLE lc4 = getLog10(c4), lc3 = getLog10(c3), lc2 = getLog10(c2), lc1 = getLog10(c1), lc0 = getLog10(c0);
    DBLE logmax = (std::max)({lc4, lc3, lc2, lc1, lc0});
    DBLE logmin = (std::min)({lc4, lc3, lc2, lc1, lc0});
    DBLE fac = std::pow(10.0, -0.5*(logmax + logmin));
    c4=c4*fac, c3=c3*fac, c2=c2*fac, c1=c1*fac, c0=c0*fac;
//    mDebug() << "mc4=" << c4 << ", c3=" << c3 << ", c2=" << c2 << ", c1=" << c1 << ", c0=" << c0;
	// c4が0なら3次式を解く
    if(std::abs(c4) < std::numeric_limits<DBLE>::epsilon()*100){
        return solve3rdR(c3, c2, c1, c0, acceptDoubleRoot);
    }


	// c1==c3==0 の場合は複二次式
	if(std::abs(c3) < math::EPS && std::abs(c1) < math::EPS) {
//        mDebug() << "複二次式解法開始 c2=" << c2;
        // c2==c0==0の場合は自明な解しか存在しない。当然重解として扱う
		if(std::abs(c2) < math::EPS && std::abs(c0) < math::EPS) {
            return acceptDoubleRoot ? std::vector<DBLE>{0} : std::vector<DBLE>();
		}

        //c4x^4 + c2x^2 + c0 =0
        auto sol_biquad = solve2ndR(c4, c2, c0, acceptDoubleRoot);
//        mDebug() <<"複二次式解"<< sol_biquad;
        std::vector<DBLE> retVec;
        if(sol_biquad.size() == 1) {
            // 複二次式が重解の場合。(これはacceptDoubleRoot==trueでないと発生しない)
            auto sol = sol_biquad.front();
            return sol > 0 ? std::vector<DBLE>{std::sqrt(sol), -std::sqrt(sol)} : retVec;
        } else {
            // 複二次式が二実解あるいは解なしの場合
            for(const auto & s: sol_biquad) {
                if(s > 0) {
                    retVec.emplace_back(std::sqrt(s));
                    retVec.emplace_back(-std::sqrt(s));
                }
            }
//            mDebug() << "複に次式解 s1, -s1, s2, -s2 ===" << retVec;
            return retVec;
        }
    } // 複二次式の場合終わり


    // フェラーリの方法
    const DBLE B3 = 0.25*c3/c4;
    const DBLE p = c2/c4 - 6*B3*B3;
    const DBLE q = c1/c4 - 2*c2/c4*B3 + 8*B3*B3*B3;
    const DBLE r = c0/c4 - c1/c4*B3 + c2/c4*B3*B3 -3*B3*B3*B3*B3;
//    mDebug() << "B3===" << B3 << "p=" << p << "q=" << q << "r=" << r;
    /*
     * y^4 + py^2 + qy + r =0,  y=x+B3  に変形
     */
    // q==0の場合は複2次式で解く。実係数ならq=0...とも限らない。
    // 現実的には倍精度でも q は 1e-7程度でしか期待できない…これに安全率10を掛ける
    /*
     * 実解しか出ないように丸めたところで、結局数値誤差によって交点が
     * トーラス上から外れるのは避けようがない。
     */
    if(std::abs(q) < 1e-6) {
//        mDebug() << "複二次式で解く！！！！ p, r===" <<p << r << B3;
        std::vector<DBLE> ys = solve4thR<DBLE>(1, 0, p, 0, r, acceptDoubleRoot);
        for(auto &y: ys) y -= B3;
//        mDebug() << "フェラーリ＋複2次式の解====" << ys;
        return ys;
    }

    // uは分解方程式 u(p+u)^2 -4ru -q^2 = 0の解
    // u^3  +  2p u^2  +  (p^2-4r) u  -  q^2  = 0
//    mDebug() << "cu3=" << 1 << "cu2=" << 2*p << "cu1=" << p*p-4*r << "cu0=" << -q*q;
//    std::cout << std::scientific << std::setprecision(15) << "cu3=" << 1 << "\ncu2=" << 2*p << "\ncu1=" << p*p-4*r << "\ncu0=" << -q*q << std::endl;

    std::vector<DBLE> us;
    us = solve3rdR<DBLE>(1.0, 2*p, p*p-4*r, -q*q, true);
    // 実数係数3次方程式なのでuは少なくとも1つの実数解を持つ。= us.front()
    // しかし、解が正であるとは限らない？？その場合sqrt(u)が複素数になる。
    // オイラーの方法を見ると、実係数方程式ならuが正なのは保証されているように見える...
//    mDebug() << "us=" << us;
    DBLE u = us.front();
    // どんなに頑張っても３次方程式の解の精度が５桁くらいになる場合は発生し得る。
    // 単体テストのEquationsolverTest::test3rd1参照。解が1e-12くらいでかつ１独立１重解の場合
    // 桁落ち回避を頑張っても最終結果の精度4桁くらいになる。
    // 結局ここで修正するのではなく、副3次方程式の方でニュートン法修正するようにした。
//    u = mod4thRbyNewton<DBLE>(0, 1, 2*p, p*p-4*r, -q*q, u, 1e-12);
//    mDebug() << "修正後のu=" << u;
    if(u >= 0) {
        std::vector<DBLE> y1s, y2s;
        // 方程式1 y^2 -sqrt(u)y +0.5*(p+u)+0.5*q*sqrt(u)/u
        y1s = solve2ndR<DBLE>(1.0, -std::sqrt(u), 0.5*(p+u)+0.5*q*sqrt(u)/u, acceptDoubleRoot);
        //mDebug() << "Disc1=" << -u -4*0.5*(p+u)+0.5*q*sqrt(u)/u;
        // 方程式2 y^2 +sqrt(u)y +0.5*(p+u)-0.5*q*sqrt(u)/u の解
        y2s = solve2ndR<DBLE>(1.0,  std::sqrt(u), 0.5*(p+u)-0.5*q*sqrt(u)/u, acceptDoubleRoot);
        // x=2の4重解ならy2sは解なし、y1sはy=4の重解になるはず
        //mDebug() << "y1s=" << y1s << ", y2s=" << y2s;
        y1s.insert(y1s.end(), y2s.begin(), y2s.end());
        for(auto &y: y1s) {
            y -= B3;
        }
//        mDebug() << "解はここでは====" << y1s;
        return y1s;
    } else {
        std::vector<std::complex<DBLE>> y1s, y2s;
        std::complex<DBLE> im(0, 1);
        std::complex<DBLE> cq(q, 0), cp(p, 0);
        constexpr DBLE half = 0.5;
        y1s = solve2ndC<DBLE>(std::complex<DBLE>(1,0), -im*std::sqrt(-u), half*((cp+u) + cq*im*std::sqrt(-u)/u), acceptDoubleRoot);
        y2s = solve2ndC<DBLE>(std::complex<DBLE>(1,0),  im*std::sqrt(-u), half*((cp+u) - cq*im*std::sqrt(-u)/u), acceptDoubleRoot);
        y1s.insert(y1s.end(), y2s.begin(), y2s.end());
        std::vector<DBLE> retvec;
        for(size_t i = 0; i < y1s.size(); ++i) {
            // 解に虚部があれば採用しない。
            if(std::abs(y1s.at(i).imag()) < std::numeric_limits<DBLE>::epsilon()*100) retvec.emplace_back(y1s.at(i).real() - B3);
        }
        mDebug() << "複素数で説いた解はここでは====" << y1s;
        return retvec;
    }


}

// TODO template<class DBLE> solveEq(std::vector<DBLE>, DBLE, bool) みたいにラップすればインターフェイスはきれいになる
//template <class DBLE>
//std::vector<DBLE> solveEqR(std::vector<DBLE>coeffs, DBLE x, bool acceptDoubleRoot)
//{
//	if(coeffs.size() == 2) {
//		return
//	}
//}


}  // end namespace math
#endif // EQUATIONSOLVER_HPP
