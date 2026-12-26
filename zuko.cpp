#include "zuko.h"
#include <algorithm>

void Zuko::reset() { Character::reset(); ball.reset(); wall.reset(); beam.reset(); released = false; }
void Zuko::special1() {
    if (canStartAction() && !guardHeld && !crouchHeld && ball.phase == ProjectilePhase::Inactive) {
        if (startSpecial(CastingSpecial1)) released = false;
    }
}
void Zuko::special2() {
    if (canStartAction() && !guardHeld && !crouchHeld && !wall.active) {
        if (startSpecial(CastingSpecial2)) released = false;
    }
}
double DragonBeam::length() const {
    if (!active) return 0;
    return (end-origin)*std::clamp(age/growTime,0.0,1.0);
}
void DragonBeam::step(double dt) {
    if (active) { age+=dt; if (age>=growTime+impactTime) reset(); }
}
void Zuko::ultimate() {
    if (canStartAction() && !guardHeld && !crouchHeld && !beam.active) {
        released=false; enter(CastingUltimate);
    }
}
void Zuko::step(double dt) {
    dt = std::clamp(dt, 0.0, 0.05);
    ball.step(dt, fireballSpec); wall.step(dt);
    if (beam.active && current != CastingUltimate) beam.reset();
    beam.step(dt); Character::step(dt);
}
void Zuko::stepAbility(double) {
    if (current == CastingUltimate) {
        if (elapsed >= 0.90 && !released) {
            beam.active=true; beam.origin=std::min(x+70.0,arenaWidth()-35.0);
            beam.end=std::min(beam.origin+680.0,arenaWidth()-12.0); beam.age=0; released=true;
        }
        if (elapsed >= 2.50) resumeGround();
    } else if (current == CastingSpecial1) {
        if (elapsed >= 0.30 && !released) {
            ball.launch(x + 120, arenaWidth() - 35, fireballSpec); released = true;
        }
        if (elapsed >= 0.51) resumeGround();
    } else if (current == CastingSpecial2) {
        if (elapsed >= 0.32 && !released) {
            wall.launch(std::min(x + 120, rightLimit() - FireWall::collisionRadius)); released = true;
        }
        if (elapsed >= 0.56) resumeGround();
    }
}
Character::Frame Zuko::abilityFrame() const {
    if (current == CastingUltimate) {
        if (elapsed < .28) return Ultimate1;
        if (elapsed < .58) return Ultimate2;
        if (elapsed < .90) return Ultimate3;
        if (elapsed < 1.77) return Ultimate4;
        if (elapsed < 1.98) return Ultimate5;
        if (elapsed < 2.23) return Ultimate6;
        return Ultimate7;
    }
    if (current == CastingSpecial1) {
        if (elapsed < 0.14) return Special1Frame1;
        if (elapsed < 0.30) return Special1Frame2;
        return Special1Frame3;
    }
    if (elapsed < 0.16) return Special2Frame1;
    if (elapsed < 0.32) return Special2Frame2;
    return Special2Frame3;
}
Character::Frame Zuko::frame() const {
    switch (current) {
    case Introducing: return elapsed < .60 ? Intro1 : Intro2;
    case HitReact: return elapsed < .14 ? Hitted1 : Hitted2;
    case LaunchPrep: return HardHit;
    case Downed: return elapsed < .18 ? Ground : Ground2;
    case Celebrating: return elapsed < .45 ? Win1 : (elapsed < .95 ? Win2 : Win3);
    case Defeated: return elapsed < .40 ? Lose1 : (elapsed < .85 ? Lose2 : (elapsed < 1.35 ? Lose3 : Lose4));
    case Walking: {
        constexpr Frame seq[]{Walk1,Walk2,Walk3,Walk2};
        return seq[static_cast<int>(elapsed/0.12)%4];
    }
    case BackingUp: {
        constexpr Frame seq[]{BackingUp1,BackingUp2,BackingUp3,BackingUp4,BackingUp5};
        return seq[static_cast<int>(elapsed/0.13)%5];
    }
    case Punching: {
        constexpr Frame seq[]{Punch1,Punch2,Punch3,Punch4,Punch5,Punch6};
        return seq[std::min(5,static_cast<int>(elapsed/0.11))];
    }
    case Kicking: {
        constexpr Frame seq[]{Kick1,Kick2,Kick3,Kick4,Kick5,Kick6,Kick7};
        return seq[std::min(6,static_cast<int>(elapsed/0.12))];
    }
    case JumpPrep: return Jump1;
    case Airborne:
        if (velocity > 230) return Jump2;
        if (velocity > -100) return Jump3;
        return Jump4;
    case Landing: return Jump5;
    default: return Character::frame();
    }
}
