#include "rem.h"
#include <algorithm>
namespace {
template <std::size_t N> Character::Frame seq(const Character::Frame (&frames)[N],double t,double frameTime) {
    return frames[std::min(N-1,static_cast<std::size_t>(std::max(0.0,t)/frameTime))];
}
}
void Rem::reset(){ Character::reset(); ice_.reset(); released_=false; oniRemaining_=0; iceDamageMultiplier_=1; }
void Rem::special1(){ if(canStartAction()&&!guardHeld&&!crouchHeld&&ice_.phase==ProjectilePhase::Inactive){if(startSpecial(CastingSpecial1))released_=false;} }
void Rem::special2(){ if(canStartAction()&&!guardHeld&&!crouchHeld){if(startSpecial(CastingSpecial2))released_=false;} }
void Rem::ultimate(){ if(canStartAction()&&!guardHeld&&!crouchHeld&&!oni()){released_=false;enter(CastingUltimate);} }
void Rem::step(double dt){dt=std::clamp(dt,0.0,.05);oniRemaining_=std::max(0.0,oniRemaining_-dt);ice_.step(dt,iceSpec);Character::step(dt);}
void Rem::stepAbility(double){
    if(current==CastingUltimate){if(elapsed>=1.15){oniRemaining_=oniDuration;resumeGround();}return;}
    const double t=attackAge();
    if(current==CastingSpecial1){if(t>=.36&&!released_){ice_.launch(x+iceOriginX,arenaWidth()-15,iceSpec);iceDamageMultiplier_=damageMultiplier();released_=true;}if(t>=.64)resumeGround();}
    else if(current==CastingSpecial2&&t>=.96)resumeGround();
}
Character::Frame Rem::abilityFrame() const {
    if(current==CastingUltimate){constexpr Frame a[]{Ultimate1,Ultimate2,Ultimate3,Ultimate4,Ultimate5};return seq(a,elapsed,.23);}
    if(current==CastingSpecial1){constexpr Frame a[]{Special1Frame1,Special1Frame2,Special1Frame3,Special1Frame4,Special1Frame5};return seq(a,attackAge(),.12);}
    constexpr Frame a[]{Special2Frame1,Special2Frame2,Special2Frame3,Special2Frame4,Special2Frame5,Special2Frame6};return seq(a,attackAge(),.16);
}
Character::Frame Rem::frame() const {
    switch(current){
    case Walking:{constexpr Frame a[]{Walk1,Walk2,Walk3,Walk4,Walk5,Walk6};return a[int(elapsed*effectiveMovementMultiplier()/.12)%6];}
    case BackingUp:{constexpr Frame a[]{BackingUp1,BackingUp2,BackingUp3,BackingUp4,BackingUp5,BackingUp6};return a[int(elapsed*effectiveMovementMultiplier()/.13)%6];}
    case JumpPrep:return Jump1;
    case Airborne:if(velocity>320)return Jump2;if(velocity>70)return Jump3;if(velocity>-180)return Jump4;return Jump5;
    case Landing:return elapsed<.05?Jump6:Jump7;
    case Punching:{constexpr Frame a[]{Punch1,Punch2,Punch3,Punch4,Punch5,Punch6};return seq(a,attackAge(),.11);}
    case Kicking:{constexpr Frame a[]{Kick1,Kick2,Kick3,Kick4,Kick5,Kick6,Kick7};return seq(a,attackAge(),.12);}
    case CrouchEnter:return elapsed<.055?Crouch1:Crouch2;
    case Crouched:return Crouch3;
    case CrouchExit:return elapsed<.055?Crouch4:Crouch5;
    case GuardEnter:return Guard1;
    case Guarding:return Guard2;
    case GuardExit:return Guard1;
    case HitReact:return elapsed<.14?Hitted1:Hitted2;
    case LaunchPrep:return HardHit;
    case Knockback:return elapsed<.15?Air1:elapsed<.34?Air2:Air3;
    case Downed:return elapsed<.16?GroundImpact:Ground;
    case Recovering:return elapsed<.24?Ground2:elapsed<.48?Ground3:Idle;
    case Defeated:return elapsed<.5?Lose1:Lose2;
    case Introducing:return elapsed<.35?Intro1:elapsed<.70?Intro2:Intro3;
    case Celebrating:return elapsed<.50?Win1:elapsed<1.0?Win2:Win3;
    default:return Character::frame();
    }
}
