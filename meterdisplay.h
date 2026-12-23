#ifndef RIFT_METERDISPLAY_H
#define RIFT_METERDISPLAY_H
#include <algorithm>
#include <cmath>
struct MeterDisplay {
    double health = 1, ultimate = 0;
    void reset(double h, double u) { health=h; ultimate=u; }
    static double approach(double value, double target, double dt) {
        target=std::clamp(target,0.0,1.0);
        const double next=value+(target-value)*(1-std::exp(-11*dt));
        return std::abs(next-target)<.001 ? target : next;
    }
    void step(double h, double u, double dt) { health=approach(health,h,dt); ultimate=approach(ultimate,u,dt); }
};
#endif
