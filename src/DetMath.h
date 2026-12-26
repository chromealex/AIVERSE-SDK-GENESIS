#pragma once
// Portable math for simulation state that must be bit-identical on every platform.
//
// libm differs between glibc, Apple and the MSVC CRT in the last bits of sin, cos, atan2,
// exp and hypot, which is enough to make a float simulation diverge between a Linux, a Mac
// and a Windows peer within a second. These versions use only +, -, *, / and sqrt (exact
// IEEE operations; contraction into FMA is off in this build) on doubles, so the same inputs
// give the same bits everywhere. Accuracy is about 1e-14 relative, far below float precision.
// Use them for state that a multiplayer session hashes (Living.h); drawing may use libm.
#include <cmath>
#include <limits>
#include <type_traits>

namespace aiverse::genesis::dmath {
namespace detail {
inline constexpr double kPi=3.14159265358979323846;
inline constexpr double kTwoPiHi=6.28318530717958623200, kTwoPiLo=2.44929359829470635445e-16;
inline constexpr double kLn2Hi=6.93147180369123816490e-01, kLn2Lo=1.90821492927058770002e-10;

// sin and cos of r in [-pi/4, pi/4] (Taylor series, error < 1e-17).
inline double sinCore(double r) {
    const double r2=r*r;
    double s=1.0/6227020800.0;                 // 1/13!
    s=1.0/39916800.0-r2*s;                     // 1/11!
    s=1.0/362880.0-r2*s;                       // 1/9!
    s=1.0/5040.0-r2*s;                         // 1/7!
    s=1.0/120.0-r2*s;                          // 1/5!
    s=1.0/6.0-r2*s;                            // 1/3!
    return r-r*r2*s;
}
inline double cosCore(double r) {
    const double r2=r*r;
    double c=1.0/479001600.0;                  // 1/12!
    c=1.0/3628800.0-r2*c;                      // 1/10!
    c=1.0/40320.0-r2*c;                        // 1/8!
    c=1.0/720.0-r2*c;                          // 1/6!
    c=1.0/24.0-r2*c;                           // 1/4!
    c=0.5-r2*c;                                // 1/2!
    return 1.0-r2*c;
}
// x = q*pi/2 + r, r in [-pi/4, pi/4]; q modulo 4.
inline int reduce(double x,double& r) {
    const double turns=std::floor(x/(2*kPi)+0.5);
    double y=(x-turns*kTwoPiHi)-turns*kTwoPiLo;        // [-pi, pi]
    const double q=std::floor(y/(kPi/2)+0.5);           // -2..2
    r=(y-q*(kTwoPiHi/4))-q*(kTwoPiLo/4);
    return (int(q)%4+4)%4;
}
inline double sinD(double x) {
    if (!std::isfinite(x)) return x-x;
    double r; const int q=reduce(x,r);
    switch (q) { case 0: return sinCore(r); case 1: return cosCore(r); case 2: return -sinCore(r); default: return -cosCore(r); }
}
inline double cosD(double x) {
    if (!std::isfinite(x)) return x-x;
    double r; const int q=reduce(x,r);
    switch (q) { case 0: return cosCore(r); case 1: return -sinCore(r); case 2: return -cosCore(r); default: return sinCore(r); }
}
// Both at once, bit for bit what cosD and sinD give, for little more than one of them.
inline void bothD(double x,double& c,double& s) {
    if (!std::isfinite(x)) { c=s=x-x; return; }
    double r; const int q=reduce(x,r); const double a=cosCore(r), b=sinCore(r);
    switch (q) { case 0: c=a; s=b; return; case 1: c=-b; s=a; return; case 2: c=-a; s=-b; return; default: c=b; s=-a; }
}
// atan of t in [0, 1].
inline double atanUnit(double t) {
    // atan(t) = pi/4 + atan((t-1)/(t+1)) above tan(pi/8), then a series for |u| <= 0.4143.
    double base=0, u=t;
    if (t>0.41421356237309503) { base=kPi/4; u=(t-1)/(t+1); }
    const double u2=u*u;
    double s=0;
    for (int k=41;k>=3;k-=2) s=1.0/k-u2*s;
    return base+(u-u*u2*s);
}
inline double atan2D(double y,double x) {
    if (std::isnan(x) || std::isnan(y)) return x+y;
    if (x==0 && y==0) return std::signbit(x) ? (std::signbit(y) ? -kPi : kPi) : y;
    const double ax=std::fabs(x), ay=std::fabs(y);
    double a=ay<=ax ? atanUnit(ay/ax) : kPi/2-atanUnit(ax/ay);
    if (x<0) a=kPi-a;
    return y<0 || (y==0 && std::signbit(y)) ? -a : a;
}
inline double expD(double x) {
    if (std::isnan(x)) return x;
    if (x>709.0) return HUGE_VAL;
    if (x<-745.0) return 0.0;
    const double k=std::floor(x/(kLn2Hi+kLn2Lo)+0.5);
    const double r=(x-k*kLn2Hi)-k*kLn2Lo;               // |r| <= 0.347
    static constexpr double inv[14]={1.0,1.0,1.0/2,1.0/6,1.0/24,1.0/120,1.0/720,1.0/5040,1.0/40320,1.0/362880,
                                     1.0/3628800,1.0/39916800,1.0/479001600,1.0/6227020800.0};   // 1/n!
    double p=inv[13];                                   // Horner on the Taylor terms up to r^13
    for (int n=12;n>=0;--n) p=p*r+inv[n];
    return std::ldexp(p,int(k));
}
// Natural logarithm: x = m 2^k exactly (frexp), log m = 2 atanh((m-1)/(m+1)).
inline double logD(double x) {
    if (std::isnan(x) || x<0) return std::numeric_limits<double>::quiet_NaN();
    if (x==0) return -HUGE_VAL;
    if (std::isinf(x)) return x;
    int k=0;
    double m=std::frexp(x,&k);                          // [0.5, 1)
    if (m<0.70710678118654752440) { m*=2; --k; }        // [sqrt(1/2), sqrt(2))
    const double s=(m-1)/(m+1), s2=s*s;                 // |s| < 0.1716
    double p=1.0/29;                                    // Horner on s^(2n)/(2n+1) up to n = 14
    for (int n=13;n>=0;--n) p=p*s2+1.0/(2*n+1);
    return (k*kLn2Hi+2*s*p)+k*kLn2Lo;
}
} // namespace detail

template<class T> T sin(T x) { static_assert(std::is_floating_point_v<T>); return T(detail::sinD(double(x))); }
template<class T> T cos(T x) { static_assert(std::is_floating_point_v<T>); return T(detail::cosD(double(x))); }
inline void sincos(double x,double& s,double& c) { detail::bothD(x,c,s); }
template<class T> T tan(T x) { static_assert(std::is_floating_point_v<T>); return T(detail::sinD(double(x))/detail::cosD(double(x))); }
template<class T> T atan2(T y,T x) { static_assert(std::is_floating_point_v<T>); return T(detail::atan2D(double(y),double(x))); }
template<class T> T exp(T x) { static_assert(std::is_floating_point_v<T>); return T(detail::expD(double(x))); }
template<class T> T log(T x) { static_assert(std::is_floating_point_v<T>); return T(detail::logD(double(x))); }
// x^y for x > 0 (0 for x = 0 and y > 0).
template<class T> T pow(T x,T y) {
    static_assert(std::is_floating_point_v<T>);
    if (x==0) return y>0 ? T(0) : T(HUGE_VAL);
    return T(detail::expD(double(y)*detail::logD(double(x))));
}
// hypot without the scaling of libm: fine for game distances (no overflow below 1e150).
template<class T> T hypot(T x,T y) { static_assert(std::is_floating_point_v<T>); return T(std::sqrt(double(x)*double(x)+double(y)*double(y))); }

} // namespace aiverse::genesis::dmath
