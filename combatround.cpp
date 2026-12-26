#include "combatround.h"
#include <cmath>
#include <algorithm>
#include <random>
namespace {
constexpr double gap = 96.0;
// Swept horizontal collision avoids skipping a target at high projectile speed.
bool swept(double before, double after, double target, double radius) {
    return target + radius >= std::min(before,after) && target - radius <= std::max(before,after);
}
bool active(const Projectile &p) { return p.phase != ProjectilePhase::Inactive; }
void impact(Projectile &p) { p.phase = ProjectilePhase::Impact; p.age = 0; }
}
void CombatRound::start(GojoAnimation &gojo, Zuko &zuko, bool useZuko, double width) {
    *this = CombatRound{};
    gojo_ = &gojo; zuko_ = &zuko; isZuko_ = useZuko;
    player_ = useZuko ? static_cast<Character*>(&zuko) : static_cast<Character*>(&gojo);
    rival_ = useZuko ? static_cast<Character*>(&gojo) : static_cast<Character*>(&zuko);
    selected_ = useZuko ? FighterId::Zuko : FighterId::Gojo;
    initialize(width);
}
void CombatRound::start(GojoAnimation &gojo, Zuko &zuko, Rem &rem, FighterId selected, FighterId opponent, double width) {
    *this = CombatRound{};
    gojo_ = &gojo; zuko_ = &zuko; rem_ = &rem; selected_ = selected; isZuko_ = selected == FighterId::Zuko;
    if (opponent == selected) opponent = selected == FighterId::Gojo ? FighterId::Zuko : FighterId::Gojo;
    auto fighter = [&](FighterId id) -> Character* {
        if (id == FighterId::Rem) return &rem;
        if (id == FighterId::Zuko) return &zuko;
        return &gojo;
    };
    player_ = fighter(selected); rival_ = fighter(opponent); initialize(width);
}
void CombatRound::start(GojoAnimation &gojo,Zuko &zuko,Rem &rem,Ellie &ellie,FighterId selected,FighterId opponent,double width){
    *this=CombatRound{};
    gojo_=&gojo;zuko_=&zuko;rem_=&rem;ellie_=&ellie;selected_=selected;isZuko_=selected==FighterId::Zuko;
    if(opponent==selected)opponent=selected==FighterId::Gojo?FighterId::Zuko:FighterId::Gojo;
    auto fighter=[&](FighterId id)->Character* {switch(id){case FighterId::Ellie:return &ellie;case FighterId::Rem:return &rem;case FighterId::Zuko:return &zuko;default:return &gojo;}};
    player_=fighter(selected);rival_=fighter(opponent);initialize(width);
}
void CombatRound::initialize(double width) {
    player_->setArenaWidth(width); rival_->setArenaWidth(width);
    player_->setFacingLeft(false); rival_->setFacingLeft(true);
    player_->beginRound(); rival_->beginRound();
    player_->place(width/2 - 250); rival_->place(width/2 + 250);
}
void CombatRound::simulateHealth(double delta) {
    if (!ready()) return;
    if (delta < 0) playerStats_.damage(-delta); else playerStats_.heal(delta);
}
void CombatRound::simulateUltimate(bool rival, double delta) {
    if (!ready()) return;
    (rival ? rivalStats_ : playerStats_).changeUltimate(delta);
}
void CombatRound::simulateStatus(StatusEffect effect, bool rival) {
    if(!ready() || ended() || introducing()) return;
    auto &effects=rival?rivalEffects_:playerEffects_;
    if(effect==StatusEffect::Burn) effects.apply(effect,StatusEffects::burnDuration);
    if(effect==StatusEffect::Freeze) effects.apply(effect,StatusEffects::freezeDuration);
}
void CombatRound::stepStatuses(double dt) {
    const double selfDamage=playerEffects_.step(dt);
    const double otherDamage=rivalEffects_.step(dt);
    playerStats_.damage(selfDamage*player_->incomingDamageMultiplier());
    rivalStats_.damage(otherDamage*rival_->incomingDamageMultiplier());
    if(ended()) { player_->setMovement(false,false); player_->setGuard(false); player_->setCrouch(false); }
}
void CombatRound::hit(double damage, bool launch, double speed, const AbilityRules *rules) {
    if (ended() || rival_->state()==Character::Introducing || player_->state()==Character::Introducing) return;
    const auto state=rival_->state();
    const bool blocked=state==Character::Guarding || state==Character::GuardEnter;
    if(rules && !blocked && rules->status!=StatusEffect::None && rules->statusProbability>0) {
        static thread_local std::mt19937 rng(std::random_device{}());
        if(rules->statusProbability>=1 || std::generate_canonical<double, 32>(rng)<rules->statusProbability)
            rivalEffects_.apply(rules->status,rules->statusDuration);
    }
    const double before = rivalStats_.health;
    rivalStats_.damage(damage * rival_->incomingDamageMultiplier()); lastDamage_ = before-rivalStats_.health;
    flash_ = 0.65; ++hits_;
    rival_->receiveHit(launch,playerOnLeft_?speed:-speed);
    if (ended()) { player_->setMovement(false,false); player_->setGuard(false); player_->setCrouch(false); }
}
void CombatRound::separate() {
    Character &left=playerOnLeft_?*player_:*rival_;
    Character &right=playerOnLeft_?*rival_:*player_;
    if(left.position()+gap>right.position()){
        right.place(std::min(right.rightLimit(),left.position()+gap));
        left.place(right.position()-gap);
    }
}
void CombatRound::separateMoving(double pb,double rb){
    Character &left=playerOnLeft_?*player_:*rival_;
    Character &right=playerOnLeft_?*rival_:*player_;
    const double oldL=playerOnLeft_?pb:rb, oldR=playerOnLeft_?rb:pb;
    if(left.position()+gap<=right.position())return;
    const double l=std::max(0.0,left.position()-oldL),r=std::max(0.0,oldR-right.position());
    if(r>l){left.place(right.position()-gap);right.place(left.position()+gap);}
    else if(l>r){right.place(left.position()+gap);left.place(right.position()-gap);}
    else {const double mid=(left.position()+right.position())*.5;left.place(mid-gap*.5);right.place(left.position()+gap);left.place(right.position()-gap);}
}
void CombatRound::melee() {
    const auto state = player_->state();
    if (state!=Character::Punching && state!=Character::Kicking) return;
    if (meleeSerial_==player_->actionSerial()) return;
    const bool heavy = state==Character::Kicking;
    const bool isEllie=selected_==FighterId::Ellie;
    if(isEllie&&!heavy)return;
    const bool isRem = selected_ == FighterId::Rem;
    const double t = isRem ? rem_->attackAge() : player_->stateAge();
    const double start = isRem ? (heavy?.24:.22) : heavy ? (isZuko_ ? .24 : .25) : (isZuko_ ? .11 : .12);
    const double end = isRem ? (heavy?.60:.48) : heavy ? (isZuko_ ? .60 : .45) : (isZuko_ ? .55 : .34);
    if (t < start || t > end || std::abs(rival_->position()-player_->position()) > (isEllie?180.0:isRem ? (heavy?Rem::heavyRange:Rem::lightRange) : (heavy?185.0:145.0))
        || std::abs(rival_->height()-player_->height()) > 105.0) return;
    meleeSerial_ = player_->actionSerial();
    const auto &rules = isEllie ? ellieRules : isRem ? remRules : isZuko_ ? zukoRules : gojoRules;
    const auto &attack=heavy?rules.heavy:rules.normal;
    hit(attack.damage*player_->damageMultiplier(),false,heavy?800:420,&attack);
}
void CombatRound::gojoEffects(double dt, double redBefore, double purpleBefore) {
    auto &red = gojo_->red; auto &blue = gojo_->blue; auto &purple = gojo_->purple;
    if (!active(red)) redHit_=false;
    if (!active(blue)) blueHit_=false;
    if (!active(purple)) purpleHit_=false;
    if (active(red) && !redHit_ && rival_->height()<155 && swept(redBefore,red.x,rival_->position(),82)) {
        redHit_=true; red.x=rival_->position(); impact(red); hit(gojoRules.special1.damage,true,820);
    }
    if (active(blue) && rival_->height()<155 && std::abs(blue.x-rival_->position())<GojoAnimation::blueSpec.forceRadius) {
        if (!blueHit_) {
            blueHit_=true;
            if (blue.phase==ProjectilePhase::Flying) impact(blue);
            hit(gojoRules.special2.damage);
        }
        if (!ended() && blue.phase==ProjectilePhase::Impact) {
            const double delta=blue.x-rival_->position();
            const double amount=std::min(std::abs(delta),440.0*dt);
            rival_->place(std::max(player_->position()+gap,rival_->position()+std::copysign(amount,delta)));
        }
    }
    if (active(purple) && !purpleHit_ && rival_->height()<300 && swept(purpleBefore,purple.x,rival_->position(),145)) {
        purpleHit_=true; hit(gojoRules.ultimate.damage,true,950); // pierces: do not stop projectile
    }
}
void CombatRound::zukoEffects(double ballBefore) {
    auto &ball=zuko_->ball; auto &beam=zuko_->beam;
    if (!active(ball)) ballHit_=false;
    
    if (!beam.active) beamHit_=false;
    if (active(ball) && !ballHit_ && rival_->height()<145 && swept(ballBefore,ball.x,rival_->position(),78)) {
        ballHit_=true; ball.x=rival_->position(); impact(ball); hit(zukoRules.special1.damage,false,420,&zukoRules.special1);
    }
    if (beam.active && !beamHit_ && rival_->height()<200 && beam.length()>0
        && swept(beam.origin,beam.origin+beam.length(),rival_->position(),55)) {
        beamHit_=true; beam.end=std::clamp(rival_->position(),beam.origin,beam.end);
        beam.age=std::max(beam.age,DragonBeam::growTime); hit(zukoRules.ultimate.damage,true,650,&zukoRules.ultimate);
    }
}
void CombatRound::resolveWall(double playerBefore,double rivalBefore) {
    const auto &wall=zuko_->wall;
    if(!isZuko_ || !wall.solid()) { wallHit_=false; return; }
    const double lo=wall.x-FireWall::collisionRadius, hi=wall.x+FireWall::collisionRadius;
    auto stop=[&](Character &c,double previous,bool owner) {
        const double now=c.position();
        const bool left=previous<=lo || (previous<hi && (owner || previous<wall.x));
        const bool contact=left ? now>lo : now<hi;
        if(contact) c.place(left?lo:hi);
        return contact;
    };
    stop(*player_,playerBefore,true);
    const bool touch=stop(*rival_,rivalBefore,false);
    // One hit per contact. Leaving the wall re-arms it; standing or pushing
    // continuously against it cannot repeatedly apply damage or refresh Burn.
    const double distance=std::abs(rival_->position()-wall.x);
    if(distance>FireWall::collisionRadius+5) wallHit_=false;
    if(touch && !wallHit_ && !ended()) {
        wallHit_=true;
        hit(zukoRules.special2.damage,false,420,&zukoRules.special2);
        // The wall's contact is environmental and always applies Burn.
        rivalEffects_.apply(StatusEffect::Burn,zukoRules.special2.statusDuration);
    }
}
void CombatRound::remEffects(double dt,double iceBefore) {
    auto &ice=rem_->ice_;
    if(!active(ice)) iceHit_=false;
    if((ice.phase==ProjectilePhase::Flying || (ice.phase==ProjectilePhase::Impact && ice.age==0)) && !iceHit_ && rival_->height()<155 && swept(iceBefore,ice.x,rival_->position(),55)) {
        iceHit_=true; ice.x=rival_->position(); impact(ice); hit(remRules.special1.damage*rem_->iceDamageMultiplier_,false,420,&remRules.special1);
    }
    if(rem_->state()!=Character::CastingSpecial2){chainConnected_=false;return;}
    if(chainSerial_!=rem_->actionSerial()){chainSerial_=rem_->actionSerial();chainConnected_=false;}
    const double t=rem_->attackAge(), dist=rival_->position()-rem_->position();
    if(!chainConnected_ && t>=.16 && t<.48 && dist<=(t<.32?380.0:Rem::chainRange) && rival_->height()<115) {
        chainConnected_=true;hit(remRules.special2.damage*rem_->damageMultiplier());
    }
    if(chainConnected_ && !ended() && t>=.25 && t<.80) {
        const double target=rem_->position()+Rem::chainGap;
        if(rival_->position()>target) rival_->place(std::max(target,rival_->position()-1050*dt));
    }
}
void CombatRound::step(double dt) {
    if (!player_) return;
    dt=std::clamp(dt,0.0,0.05); flash_=std::max(0.0,flash_-dt);
    const auto oldRed=gojo_->red, oldPurple=gojo_->purple, oldBall=zuko_->ball;
    const auto oldIce=rem_?rem_->ice_:Projectile{};
    const auto oldEllie=ellie_?ellie_->shots_:std::array<Ellie::Shot,3>{};
    const double playerBefore=player_->position(), rivalBefore=rival_->position();
    player_->setStatusMovementFactor(playerEffects_.movementFactor());
    rival_->setStatusMovementFactor(rivalEffects_.movementFactor());
    player_->step(dt); rival_->step(dt); separateMoving(playerBefore,rivalBefore);
    if(!ended() && !introducing()) {
        stepStatuses(dt);
        resolveWall(playerBefore,rivalBefore);
        separate();
    }
    if (ended()) {
        if (!finished_) {
            koAge_+=dt;
            if (koAge_>=1.85) { player_->finishRound(true); rival_->finishRound(false); finished_=true; }
        }
        return;
    }
    if (player_->state()==Character::Introducing || rival_->state()==Character::Introducing) return;
    melee();
    if (!ended()) {
        if (isZuko_) zukoEffects(active(oldBall)?oldBall.x:zuko_->ball.x);
        else if(selected_==FighterId::Ellie) ellieEffects(dt,oldEllie);
        else if(selected_==FighterId::Rem) remEffects(dt,active(oldIce)?oldIce.x:rem_->ice_.x);
        else if (selected_ == FighterId::Gojo) gojoEffects(dt,active(oldRed)?oldRed.x:gojo_->red.x,active(oldPurple)?oldPurple.x:gojo_->purple.x);
    }
    separate();
}

void CombatRound::ellieEffects(double dt,const std::array<Ellie::Shot,3>& before){
    auto &e=*ellie_;
    for(size_t i=0;i<e.shots_.size();++i){
        auto &s=e.shots_[i];if(!s.active||s.impact)continue;
        const double from=before[i].active&&!before[i].impact&&s.age>dt+1e-8?before[i].x:s.x-s.direction*(s.kind==Ellie::EffectKind::Molotov?Ellie::bottleSpeed:Ellie::arrowSpeed)*dt;
        const bool bottle=s.kind==Ellie::EffectKind::Molotov;
        if(swept(from,s.x,rival_->position(),46)&&s.height>=rival_->height()-8&&s.height<=rival_->height()+225){
            s.x=rival_->position();s.impact=true;s.age=0;
            const auto &rule=bottle?ellieRules.special1:s.kind==Ellie::EffectKind::ExplosiveArrow?ellieRules.special2:ellieRules.normal;
            hit(rule.damage,false,s.kind==Ellie::EffectKind::Arrow?420:620,&rule);
            if(s.kind==Ellie::EffectKind::Arrow)s.active=false;
        }else if(bottle&&s.height<=0){
            s.impact=true;s.age=0;e.fireX_=s.x;e.fireRemaining_=Ellie::fireDuration;e.fireContact_=false;
        }
    }
    if(e.fireRemaining_>0){
        const bool inside=std::abs(rival_->position()-e.fireX_)<=Ellie::fireRadius&&rival_->height()<45;
        if(inside&&!e.fireContact_){const AbilityRules zone{StatusEffect::Burn,35,0,1,1,5};hit(zone.damage,false,300,&zone);}
        e.fireContact_=inside;
    }
    if(e.state()!=Character::CastingUltimate)return;
    if(ellieUltSerial_!=e.actionSerial()){ellieUltSerial_=e.actionSerial();ellieWarp_=ellieFirstHit_=ellieLastHit_=false;}
    const double t=e.stateAge();
    if(t>=.84&&!ellieWarp_){
        ellieWarp_=true;playerOnLeft_=!playerOnLeft_;
        const double dir=playerOnLeft_?-1:1;
        rival_->place(std::clamp(rival_->position(),Character::minX+(dir<0?125.0:0),rival_->rightLimit()-(dir>0?125.0:0)));
        e.place(rival_->position()+dir*125);e.setFacingLeft(!playerOnLeft_);rival_->setFacingLeft(playerOnLeft_);
    }
    if(t>=1.02&&!ellieFirstHit_){ellieFirstHit_=true;hit(150,false,420);}
    if(t>=1.15&&t<1.52)e.place(e.position()+(playerOnLeft_?-1:1)*180*dt);
    if(t>=1.64&&!ellieLastHit_){ellieLastHit_=true;hit(ellieRules.ultimate.damage-150,false,850);}
}
