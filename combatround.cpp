#include "combatround.h"
#include <cmath>
#include <algorithm>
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
    gojo_ = &gojo; zuko_ = &zuko; selected_ = selected; isZuko_ = selected == FighterId::Zuko;
    if (opponent == selected) opponent = selected == FighterId::Gojo ? FighterId::Zuko : FighterId::Gojo;
    auto fighter = [&](FighterId id) -> Character* {
        if (id == FighterId::Rem) return &rem;
        if (id == FighterId::Zuko) return &zuko;
        return &gojo;
    };
    player_ = fighter(selected); rival_ = fighter(opponent); initialize(width);
}
void CombatRound::initialize(double width) {
    player_->setArenaWidth(width); rival_->setArenaWidth(width);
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
void CombatRound::hit(double damage, bool launch, double speed) {
    if (ended() || rival_->state()==Character::Introducing || player_->state()==Character::Introducing) return;
    const double before = rivalStats_.health;
    rivalStats_.damage(damage); lastDamage_ = before-rivalStats_.health;
    flash_ = 0.65; ++hits_;
    rival_->receiveHit(launch,speed);
    if (ended()) { player_->setMovement(false,false); player_->setGuard(false); player_->setCrouch(false); }
}
void CombatRound::separate() {
    // Fixed facing in this first prototype: P1 stays on the left, dummy on right.
    if (player_->position()+gap > rival_->position()) {
        rival_->place(std::max(rival_->position(),Character::minX+gap));
        player_->place(rival_->position()-gap);
    }
}
void CombatRound::melee() {
    if (selected_ == FighterId::Rem) return;
    const auto state = player_->state();
    if (state!=Character::Punching && state!=Character::Kicking) return;
    if (meleeSerial_==player_->actionSerial()) return;
    const bool heavy = state==Character::Kicking;
    const double t = player_->stateAge();
    const double start = heavy ? (isZuko_ ? .24 : .25) : (isZuko_ ? .11 : .12);
    const double end = heavy ? (isZuko_ ? .60 : .45) : (isZuko_ ? .55 : .34);
    if (t < start || t > end || rival_->position()-player_->position() > (heavy?185.0:145.0)
        || std::abs(rival_->height()-player_->height()) > 105.0) return;
    meleeSerial_ = player_->actionSerial();
    const auto &rules = isZuko_ ? zukoRules : gojoRules;
    hit(heavy ? rules.heavy.damage : rules.normal.damage);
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
    auto &ball=zuko_->ball; auto &wall=zuko_->wall; auto &beam=zuko_->beam;
    if (!active(ball)) ballHit_=false;
    if (!wall.active) wallHit_=false;
    if (!beam.active) beamHit_=false;
    if (active(ball) && !ballHit_ && rival_->height()<145 && swept(ballBefore,ball.x,rival_->position(),78)) {
        ballHit_=true; ball.x=rival_->position(); impact(ball); hit(zukoRules.special1.damage);
    }
    if (wall.active && !wallHit_ && wall.age>=FireWall::riseTime && wall.age<FireWall::riseTime+FireWall::holdTime
        && rival_->height()<150 && std::abs(wall.x-rival_->position())<100) {
        wallHit_=true; hit(zukoRules.special2.damage);
    }
    if (beam.active && !beamHit_ && rival_->height()<200 && beam.length()>0
        && swept(beam.origin,beam.origin+beam.length(),rival_->position(),55)) {
        beamHit_=true; beam.end=std::clamp(rival_->position(),beam.origin,beam.end);
        beam.age=std::max(beam.age,DragonBeam::growTime); hit(zukoRules.ultimate.damage,true,650);
    }
}
void CombatRound::step(double dt) {
    if (!player_) return;
    dt=std::clamp(dt,0.0,0.05); flash_=std::max(0.0,flash_-dt);
    const auto oldRed=gojo_->red, oldPurple=gojo_->purple, oldBall=zuko_->ball;
    player_->step(dt); rival_->step(dt); separate();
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
        else if (selected_ == FighterId::Gojo) gojoEffects(dt,active(oldRed)?oldRed.x:gojo_->red.x,active(oldPurple)?oldPurple.x:gojo_->purple.x);
    }
    separate();
}
