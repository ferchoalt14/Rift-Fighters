#ifndef STATUSEFFECTS_H
#define STATUSEFFECTS_H
#include "combatdata.h"
#include <array>
#include <cmath>

// One timer per effect; no stacks. Refreshing Burn keeps its tick cadence.
class StatusEffects {
public:
    static constexpr double burnDuration = 5.0;
    static constexpr double burnTick = 1.0;
    static constexpr double burnDamage = 10.0;
    static constexpr double freezeDuration = 5.0;
    static constexpr double freezeMovement = .65;
    void apply(StatusEffect effect, double duration) {
        if (effect != StatusEffect::Burn && effect != StatusEffect::Freeze) return;
        if (duration <= 0) return;
        auto &e = effects_[static_cast<unsigned>(effect)];
        if (e.remaining <= 0) e.tickAge = 0;
        e.remaining = std::max(e.remaining,duration);
    }
    double remaining(StatusEffect effect) const { return effects_[static_cast<unsigned>(effect)].remaining; }
    bool active(StatusEffect effect) const { return remaining(effect)>0; }
    double movementFactor() const { return active(StatusEffect::Freeze)?freezeMovement:1.0; }
    double step(double dt) {
        double damage=0;
        for (unsigned i=1;i<effects_.size();++i) {
            auto &e=effects_[i];
            if(e.remaining<=0) continue;
            const double elapsed=std::min(e.remaining,std::max(0.0,dt));
            e.remaining=std::max(0.0,e.remaining-elapsed);
            if(i==static_cast<unsigned>(StatusEffect::Burn)) {
                e.tickAge+=elapsed;
                while(e.tickAge+1e-9>=burnTick) { e.tickAge=std::max(0.0,e.tickAge-burnTick); damage+=burnDamage; }
            }
            if(e.remaining<1e-9) e={};
        }
        return damage;
    }
private:
    struct Timer { double remaining=0, tickAge=0; };
    std::array<Timer,6> effects_{};
};
#endif
