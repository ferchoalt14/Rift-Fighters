#include "ellie.h"
#include <algorithm>
#include <cmath>
namespace {template<size_t N> Character::Frame seq(const Character::Frame (&a)[N],double t,double interval) {return a[std::min(N-1,static_cast<size_t>(std::max(0.0,t)/interval))];}}
void Ellie::reset(){Character::reset();shots_={};releasedSerial_=0;fireRemaining_=fireX_=0;fireContact_=false;}
void Ellie::special1(){const auto &s=shots_[static_cast<int>(EffectKind::Molotov)];if(!s.active||s.impact)startSpecial(CastingSpecial1);}
void Ellie::special2(){const auto &s=shots_[static_cast<int>(EffectKind::ExplosiveArrow)];if(!s.active||s.impact)startSpecial(CastingSpecial2);}
void Ellie::ultimate(){if(canStartAction()&&!guardHeld&&!crouchHeld)enter(CastingUltimate);}
void Ellie::release(EffectKind kind){
    auto &s=shots_[static_cast<int>(kind)];
    const double dir=facingLeft_?-1:1;
    s={kind,true,false,std::clamp(x+dir*62,minX,rightLimit()),kind==EffectKind::Molotov?112.0:shotHeight,0,0,dir};
}
void Ellie::step(double dt){
    Character::step(dt);
    if(releasedSerial_!=serial){
        if(current==Punching&&elapsed>=.70){release(EffectKind::Arrow);releasedSerial_=serial;}
        else if(current==CastingSpecial2&&elapsed>=.70){release(EffectKind::ExplosiveArrow);releasedSerial_=serial;}
        else if(current==CastingSpecial1&&elapsed>=.48){release(EffectKind::Molotov);releasedSerial_=serial;}
    }
    for(auto &s:shots_)if(s.active){
        s.age+=dt;
        if(s.impact){if(s.age>=.42)s.active=false;continue;}
        const bool bottle=s.kind==EffectKind::Molotov;
        const double move=(bottle?bottleSpeed:arrowSpeed)*dt;
        s.x+=s.direction*move;s.traveled+=move;
        if(bottle)s.height=std::max(0.0,112*(1-s.age/bottleFlight)+95*std::sin(3.141592653589793*std::min(1.0,s.age/bottleFlight)));
        if(!bottle&&s.traveled>=arrowRange)s.active=false;
        if(s.x<0||s.x>arenaWidth()){
            if(bottle){s.x=std::clamp(s.x,minX,rightLimit());s.height=0;}else s.active=false;
        }
    }
    fireRemaining_=std::max(0.0,fireRemaining_-dt);if(fireRemaining_<=0)fireContact_=false;
}
void Ellie::stepAbility(double){
    if((current==CastingSpecial1&&elapsed>=.65)||(current==CastingSpecial2&&elapsed>=1.0)||(current==CastingUltimate&&elapsed>=1.82))resumeGround();
}
Character::Frame Ellie::abilityFrame() const {
    constexpr Frame arrow[]={Punch1,Punch2,Punch3,Punch4,Punch5,Punch6,ExtraPunch7,ExtraPunch8,ExtraPunch9,ExtraPunch10};
    constexpr Frame bottle[]={Special1Frame1,Special1Frame2,Special1Frame3,Special1Frame4,Special1Frame5};
    constexpr Frame ult[]={Ultimate1,Ultimate2,Ultimate3,Ultimate4,Ultimate5,Ultimate6,Ultimate7,Ultimate8,Ultimate9,Ultimate10,Ultimate11,Ultimate12,ExtraUltimate13};
    if(current==CastingSpecial1)return seq(bottle,elapsed,.13);
    if(current==CastingSpecial2)return seq(arrow,elapsed,.10);
    if(current==CastingUltimate)return seq(ult,elapsed,.14);
    return Idle;
}
Character::Frame Ellie::frame() const {
    switch(current){
    case Introducing:{constexpr Frame a[]={Intro1,Intro2,Intro3,ExtraIntro4,ExtraIntro5};return seq(a,elapsed,.25);}
    case Walking:{constexpr Frame a[]={Walk1,Walk2,Walk3,Walk4};return a[int(elapsed/.12)%4];}
    case BackingUp:{constexpr Frame a[]={BackingUp1,BackingUp2,BackingUp3,BackingUp4};return a[int(elapsed/.13)%4];}
    case JumpPrep:return Jump1;case Airborne:return velocity>320?Jump2:velocity>70?Jump3:velocity>-180?Jump4:Jump5;case Landing:return Jump6;
    case CrouchEnter:return elapsed<.055?Crouch1:Crouch2;case Crouched:return Crouch3;case CrouchExit:return Crouch4;
    case GuardEnter:return Guard1;case Guarding:return Guard2;case GuardExit:return ExtraGuard3;
    case Punching:{constexpr Frame a[]={Punch1,Punch2,Punch3,Punch4,Punch5,Punch6,ExtraPunch7,ExtraPunch8,ExtraPunch9,ExtraPunch10};return seq(a,elapsed,.10);}
    case Kicking:{constexpr Frame a[]={Kick1,Kick2,Kick3,Kick4,Kick5,Kick6};return seq(a,elapsed,.11);}
    case HitReact:return elapsed<.09?Hitted1:elapsed<.18?Hitted2:ExtraHitted3;
    case LaunchPrep:return HardHit;case Knockback:return elapsed<.15?Air1:elapsed<.34?Air2:Air3;
    case Downed:return elapsed<.20?Ground:Ground2;case Recovering:return elapsed<.35?Ground3:elapsed<.60?ExtraGround4:Idle;
    case Celebrating:return elapsed<.4?Win1:elapsed<.8?Win2:Win3;
    case Defeated:return elapsed<.4?Lose1:elapsed<.8?Lose2:Lose3;
    default:return Character::frame();
    }
}
