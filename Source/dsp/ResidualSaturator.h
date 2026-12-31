#pragma once
#include <cmath>
// First-order antiderivative averaging of the nonlinear residual. The linear
// feedthrough is not delayed, so DI/host timing stays unchanged. This reduces
// aliasing; it is deliberately not described as an ideal bandlimited clipper.
class ResidualSaturator {
public:
  void reset() noexcept { previous=primitive=0; primed=true; }
  double process(double x,bool refined) noexcept {
    const double shaped=x/(1+std::abs(x));
    if(!refined){previous=x;primed=false;return shaped;}
    if(!primed){primitive=integral(previous);primed=true;}
    const double current=integral(x),delta=x-previous;
    const double mid=.5*(x+previous);
    const double residual=std::abs(delta)<1.e-5*(1+std::abs(x)+std::abs(previous))
        ? -mid*std::abs(mid)/(1+std::abs(mid)) : (current-primitive)/delta;
    previous=x;primitive=current;
    return x+residual;
  }
private:
  static double integral(double x) noexcept {
    const double a=std::abs(x);
    // Avoid cancellation of a-log1p(a)-a*a/2 near silence.
    if(a<.001)return a*a*a*(-1./3+a*(.25+a*(-.2+a/6)));
    return a-std::log1p(a)-.5*a*a;
  }
  double previous=0,primitive=0;bool primed=true;
};
