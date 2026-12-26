#ifndef RIFT_COOLDOWN_H
#define RIFT_COOLDOWN_H
#include <algorithm>

// Charges are independent of status effects (which never stack).
struct CooldownSpec {
    int maximum = 1;
    double firstSeconds = 8.0;
    double nextSeconds = 8.0;
};
class AbilityCharges {
public:
    explicit AbilityCharges(CooldownSpec spec = {}) : spec_(spec) { reset(); }
    void reset() { available_ = spec_.maximum; remaining_ = interval_ = 0.0; }
    bool consume() {
        if (available_ <= 0) return false;
        // Only start a fresh long recharge when leaving full capacity.
        if (available_ == spec_.maximum) remaining_ = interval_ = spec_.firstSeconds;
        --available_;
        return true;
    }
    void step(double dt) {
        if (available_ >= spec_.maximum || dt <= 0) return;
        remaining_ -= dt;
        while (remaining_ <= 1e-9 && available_ < spec_.maximum) {
            ++available_;
            if (available_ == spec_.maximum) { remaining_ = interval_ = 0; break; }
            interval_ = spec_.nextSeconds;
            remaining_ += interval_;
        }
    }
    int available() const { return available_; }
    int maximum() const { return spec_.maximum; }
    double remaining() const { return std::max(0.0, remaining_); }
    bool recharging() const { return available_ < spec_.maximum; }
    double progress() const { return !recharging() ? 1.0 : std::clamp(1.0-remaining_/interval_,0.0,1.0); }
private:
    CooldownSpec spec_;
    int available_ = 0;
    double remaining_ = 0, interval_ = 0;
};
// Central balance values: initial recharge, then each following missing charge.
namespace SpecialCooldowns {
inline constexpr CooldownSpec gojoRed{1,8,8}, gojoBlue{1,7,7};
inline constexpr CooldownSpec zukoBall{3,7.5,3.5}, zukoWall{1,10,10};
inline constexpr CooldownSpec remIce{3,9,4.5}, remChain{1,9,9};
inline constexpr CooldownSpec ellieMolotov{2,9,4.5}, ellieArrow{1,7.5,7.5};
}
#endif
