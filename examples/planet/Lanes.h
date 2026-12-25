#pragma once
// Eight numbers worked on together, in plain C++: compilers turn the loops into vector instructions on every target of
// the viewer (wasm SIMD128, SSE, NEON), and no target needs code of its own.
#include <cmath>
#include <cstdint>
#include <type_traits>

#if defined(__GNUC__) || defined(__clang__)
#define GENESIS_LANES inline __attribute__((always_inline))
#else
// MSVC builds the checks only, never the page. Told to inline every operator it ran out of memory on one ground function.
#define GENESIS_LANES inline
#endif

namespace genesis::planet {

inline constexpr int kLanes=8;

template<class T> struct Lanes {
    using Mask=std::conditional_t<sizeof(T)==8,std::int64_t,std::int32_t>;
    alignas(16) T v[kLanes];
    Lanes()=default;
    GENESIS_LANES Lanes(T a) { for (int i=0;i<kLanes;++i) v[i]=a; }
    template<class S> requires std::is_arithmetic_v<S> GENESIS_LANES Lanes(S a) : Lanes(T(a)) {}
    template<class S> GENESIS_LANES explicit Lanes(const Lanes<S>& a) { for (int i=0;i<kLanes;++i) v[i]=T(a.v[i]); }
    T& operator[](int i) { return v[i]; }
    T operator[](int i) const { return v[i]; }

#define GENESIS_OP(op) friend GENESIS_LANES Lanes operator op(const Lanes& a,const Lanes& b) { Lanes o; for (int i=0;i<kLanes;++i) o.v[i]=T(a.v[i] op b.v[i]); return o; }
    GENESIS_OP(+) GENESIS_OP(-) GENESIS_OP(*) GENESIS_OP(/)
#undef GENESIS_OP
#define GENESIS_OP(op) friend GENESIS_LANES Lanes<Mask> operator op(const Lanes& a,const Lanes& b) { Lanes<Mask> o; for (int i=0;i<kLanes;++i) o.v[i]=a.v[i] op b.v[i] ? Mask(-1) : Mask(0); return o; }
    GENESIS_OP(<) GENESIS_OP(>) GENESIS_OP(<=) GENESIS_OP(>=)
#undef GENESIS_OP
    GENESIS_LANES Lanes& operator+=(const Lanes& b) { return *this=*this+b; }
    GENESIS_LANES Lanes& operator-=(const Lanes& b) { return *this=*this-b; }
    GENESIS_LANES Lanes& operator*=(const Lanes& b) { return *this=*this*b; }
    friend GENESIS_LANES Lanes operator-(const Lanes& a) { return Lanes(T(0))-a; }
};
using Bits=Lanes<std::uint32_t>;
#define GENESIS_OP(op) GENESIS_LANES Bits operator op(const Bits& a,const Bits& b) { Bits o; for (int i=0;i<kLanes;++i) o.v[i]=a.v[i] op b.v[i]; return o; }
GENESIS_OP(^) GENESIS_OP(&)
#undef GENESIS_OP
GENESIS_LANES Bits operator>>(const Bits& a,int s) { Bits o; for (int i=0;i<kLanes;++i) o.v[i]=a.v[i]>>s; return o; }

template<class T,class M> GENESIS_LANES Lanes<T> pick(const Lanes<M>& m,const Lanes<T>& a,const Lanes<T>& b) { Lanes<T> o; for (int i=0;i<kLanes;++i) o.v[i]=m.v[i] ? a.v[i] : b.v[i]; return o; }
template<class M> GENESIS_LANES bool any(const Lanes<M>& m) { M o=0; for (int i=0;i<kLanes;++i) o|=m.v[i]; return o!=0; }
template<class T> GENESIS_LANES Lanes<T> least(const Lanes<T>& a,const Lanes<T>& b) { Lanes<T> o; for (int i=0;i<kLanes;++i) o.v[i]=a.v[i]<b.v[i] ? a.v[i] : b.v[i]; return o; }
template<class T> GENESIS_LANES Lanes<T> most(const Lanes<T>& a,const Lanes<T>& b) { Lanes<T> o; for (int i=0;i<kLanes;++i) o.v[i]=a.v[i]>b.v[i] ? a.v[i] : b.v[i]; return o; }
template<class T> GENESIS_LANES Lanes<T> size(const Lanes<T>& a) { return most(a,-a); }
template<class T> GENESIS_LANES Lanes<T> root(const Lanes<T>& a) { Lanes<T> o; for (int i=0;i<kLanes;++i) o.v[i]=std::sqrt(a.v[i]); return o; }
// Floats stand for places inside one tile, far below 2^31; doubles for a whole planet in cells of millimetres.
GENESIS_LANES Lanes<float> whole(const Lanes<float>& a) { Lanes<float> o; for (int i=0;i<kLanes;++i) { const float t=float(std::int32_t(a.v[i])); o.v[i]=t-(t>a.v[i] ? 1.f : 0.f); } return o; }
GENESIS_LANES Lanes<double> whole(const Lanes<double>& a) { Lanes<double> o; for (int i=0;i<kLanes;++i) o.v[i]=std::floor(a.v[i]); return o; }
GENESIS_LANES Bits cells(const Lanes<float>& a) { Bits o; for (int i=0;i<kLanes;++i) o.v[i]=std::uint32_t(std::int32_t(a.v[i])); return o; }
GENESIS_LANES Bits cells(const Lanes<double>& a) { Bits o; for (int i=0;i<kLanes;++i) o.v[i]=std::uint32_t(std::int64_t(a.v[i])); return o; }
template<class F> GENESIS_LANES F number(const Bits& a) { F o; for (int i=0;i<kLanes;++i) o.v[i]=decltype(o.v[0]+0)(std::int32_t(a.v[i])); return o; }   // below 2^31

template<class T> GENESIS_LANES Lanes<T> clamp(const Lanes<T>& a,const Lanes<T>& lo,const Lanes<T>& hi) { return least(most(a,lo),hi); }
template<class T> GENESIS_LANES Lanes<T> clamp01(const Lanes<T>& a) { return least(most(a,Lanes<T>(T(0))),Lanes<T>(T(1))); }
template<class T> GENESIS_LANES Lanes<T> fract(const Lanes<T>& a) { return a-whole(a); }
template<class T,class S> GENESIS_LANES Lanes<T> mix(const Lanes<T>& a,const Lanes<T>& b,const S& t) { return a+(b-a)*t; }
template<class T> GENESIS_LANES Lanes<T> smooth(double a,double b,const Lanes<T>& x) { const auto t=clamp01((x-T(a))*T(1/(b-a))); return t*t*(T(3)-T(2)*t); }
template<class T> GENESIS_LANES Lanes<T> smooth(const Lanes<T>& a,const Lanes<T>& b,const Lanes<T>& x) { const auto t=clamp01((x-a)/(b-a)); return t*t*(T(3)-T(2)*t); }
// Cosine and sine of whole turns.
template<class T> GENESIS_LANES void turn(const Lanes<T>& turns,Lanes<T>& c,Lanes<T>& s) {
    const auto x=turns-whole(turns+T(.5)), a=size(x);
    const auto far=a>Lanes<T>(T(.25));
    const auto y=pick(far,T(.5)-a,a)*T(6.283185307179586), q=y*y;
    const auto co=T(1)+q*(T(-1./2)+q*(T(1./24)+q*(T(-1./720)+q*(T(1./40320)+q*T(-1./3628800)))));
    const auto si=y*(T(1)+q*(T(-1./6)+q*(T(1./120)+q*(T(-1./5040)+q*(T(1./362880)+q*T(-1./39916800))))));
    c=pick(far,-co,co); s=pick(x<Lanes<T>(T(0)),-si,si);
}

// 2^x and log2(x > 0), good to seven digits; the same bits on every target, which the library's are not.
template<class T> GENESIS_LANES Lanes<T> exp2(const Lanes<T>& a) {
    const auto x=clamp(a,Lanes<T>(T(-60)),Lanes<T>(T(60))), n=whole(x), f=x-n;
    const auto p=T(1)+f*(T(.693147180559945)+f*(T(.240226506959101)+f*(T(.0555041086648216)+f*(T(.00961812910762848)+f*(T(.00133335581464284)+f*(T(1.54035303933816e-4)+f*(T(1.52527338040598e-5)+f*T(1.32154867901443e-6))))))));
    Lanes<T> o;
    for (int i=0;i<kLanes;++i) {
        union { float f; std::uint32_t u; } k;
        k.u=std::uint32_t(std::int32_t(n.v[i])+127)<<23;
        o.v[i]=p.v[i]*T(k.f);
    }
    return o;
}
template<class T> GENESIS_LANES Lanes<T> log2(const Lanes<T>& a) {
    Lanes<T> e, m;
    for (int i=0;i<kLanes;++i) {
        union { float f; std::uint32_t u; } k;
        k.f=float(a.v[i]);
        const std::int32_t n=std::int32_t((k.u-0x3f3504f3u)>>23)-(k.u<0x3f3504f3u ? 512 : 0);
        k.u=std::uint32_t(127-n)<<23;
        e.v[i]=T(n); m.v[i]=a.v[i]*T(k.f);
    }
    const auto t=(m-T(1))/(m+T(1)), q=t*t;
    return e+t*(T(2.88539008177793)+q*(T(.961796693925976)+q*(T(.577078016355585)+q*(T(.412198583111132)+q*T(.320598897975325)))));
}
template<class T> GENESIS_LANES Lanes<T> power(const Lanes<T>& a,double b) { return exp2(log2(most(a,Lanes<T>(T(1e-12))))*Lanes<T>(T(b))); }

template<class F> struct Vec3 {
    F x, y, z;
    friend GENESIS_LANES Vec3 operator+(const Vec3& a,const Vec3& b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
    friend GENESIS_LANES Vec3 operator-(const Vec3& a,const Vec3& b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
    friend GENESIS_LANES Vec3 operator*(const Vec3& a,const F& s) { return {a.x*s,a.y*s,a.z*s}; }
};
template<class F> GENESIS_LANES F dot(const Vec3<F>& a,const Vec3<F>& b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
template<class F> GENESIS_LANES Vec3<F> cross(const Vec3<F>& a,const Vec3<F>& b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
template<class F> GENESIS_LANES Vec3<F> mix(const Vec3<F>& a,const Vec3<F>& b,const F& t) { return a+(b-a)*t; }

} // namespace genesis::planet
