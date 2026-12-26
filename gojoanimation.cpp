#include "gojoanimation.h"
#include <algorithm>
namespace {
constexpr double ultimateTimes[] = {0.14,0.16,0.18,0.19,0.18,0.19,0.20,0.22,0.22,0.25,0.20,0.24};
constexpr double ultimateRelease = 2.13; // beginning of frame 12, after the release gesture
constexpr double ultimateEnd = 2.37;
}
void GojoAnimation::reset() {
    Character::reset(); red.reset(); blue.reset(); purple.reset(); released=false;
}
void GojoAnimation::startCast(State next, const Projectile &p) {
    if (canStartAction() && !guardHeld && !crouchHeld && p.phase == ProjectilePhase::Inactive) {
        if (next==CastingUltimate) { released=false; enter(next); }
        else if (startSpecial(next)) released=false;
    }
}
void GojoAnimation::castRed() { startCast(CastingSpecial1,red); }
void GojoAnimation::castBlue() { startCast(CastingSpecial2,blue); }
void GojoAnimation::castPurple() { startCast(CastingUltimate,purple); }
void GojoAnimation::step(double dt) {
    dt=std::clamp(dt,0.0,0.05);
    red.step(dt,redSpec); blue.step(dt,blueSpec); purple.step(dt,purpleSpec);
    Character::step(dt);
}
void GojoAnimation::stepAbility(double) {
    Projectile *p = &red; const AbilitySpec *spec = &redSpec;
    double releaseTime=0.57, endTime=0.78;
    if (current==CastingSpecial2) { p=&blue; spec=&blueSpec; }
    else if (current==CastingUltimate) { p=&purple; spec=&purpleSpec; releaseTime=ultimateRelease; endTime=ultimateEnd; }
    if (elapsed>=releaseTime && !released) {
        p->launch(x+100.0,arenaWidth()-35.0,*spec); released=true;
    }
    if (elapsed>=endTime) resumeGround();
}
Character::Frame GojoAnimation::abilityFrame() const {
    if (current==CastingUltimate) {
        double t=elapsed;
        for (int i=0;i<12;++i) { if (t<ultimateTimes[i]) return static_cast<Frame>(Ultimate1+i); t-=ultimateTimes[i]; }
        return Ultimate12;
    }
    const bool isBlue=current==CastingSpecial2;
    const int first=isBlue?Blue1:Red1;
    int index=0;
    if (elapsed>=0.13) index=1;
    if (elapsed>=0.27) index=2;
    if (elapsed>=0.40) index=3;
    if (elapsed>=0.57) index=2;
    return static_cast<Frame>(first+index);
}

Character::Frame GojoAnimation::frame() const {
    if (current == Celebrating) return elapsed < .45 ? Win1 : (elapsed < .95 ? Win2 : Win3);
    if (current == Defeated) {
        if (elapsed < .40) return Lose1;
        if (elapsed < .80) return Lose2;
        if (elapsed < 1.30) return Lose3;
        return elapsed < 1.90 ? Lose4 : Lose5;
    }
    return Character::frame();
}
