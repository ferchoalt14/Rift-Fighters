#ifndef COMBATROUND_H
#define COMBATROUND_H
#include "gojoanimation.h"
#include "zuko.h"
#include "rem.h"
#include "ellie.h"
enum class FighterId { Gojo, Zuko, Rem, Ellie };
#include "combatdata.h"
#include "statuseffects.h"

// Standalone training match: only player input is accepted. The dummy still
// receives simulation updates, reactions and displacement from abilities.
class CombatRound {
public:
    void start(GojoAnimation &gojo, Zuko &zuko, bool useZuko, double width);
    void start(GojoAnimation &gojo, Zuko &zuko, Rem &rem, FighterId selected, FighterId opponent, double width);
    void start(GojoAnimation &gojo, Zuko &zuko, Rem &rem, Ellie &ellie, FighterId selected, FighterId opponent, double width);
    void simulateHealth(double delta);
    void simulateUltimate(bool rival, double delta);
    void simulateStatus(StatusEffect effect, bool rival=false);
    const StatusEffects &playerEffects() const { return playerEffects_; }
    const StatusEffects &rivalEffects() const { return rivalEffects_; }
    void step(double dt);
    Character &player() const { return *player_; }
    Character &rival() const { return *rival_; }
    const CombatStats &playerStats() const { return playerStats_; }
    const CombatStats &rivalStats() const { return rivalStats_; }
    bool ready() const { return player_ && rival_; }
    bool introducing() const { return ready() && (player_->state()==Character::Introducing || rival_->state()==Character::Introducing); }
    bool ended() const { return rivalStats_.defeated(); }
    bool resultsShown() const { return finished_; }
    double damageFlash() const { return flash_; }
    double lastDamage() const { return lastDamage_; }
    int hitCount() const { return hits_; }
    bool remChainConnected() const { return selected_==FighterId::Rem && chainConnected_ && player_ && player_->state()==Character::CastingSpecial2; }
private:
    GojoAnimation *gojo_ = nullptr;
    Zuko *zuko_ = nullptr;
    Rem *rem_ = nullptr;
    Ellie *ellie_ = nullptr;
    bool playerOnLeft_=true;
    unsigned ellieUltSerial_=0;
    bool ellieWarp_=false, ellieFirstHit_=false, ellieLastHit_=false;
    void ellieEffects(double dt,const std::array<Ellie::Shot,3>& before);
    void separateMoving(double playerBefore,double rivalBefore);
    bool iceHit_ = false, chainConnected_ = false;
    unsigned chainSerial_ = 0;
    Character *player_ = nullptr, *rival_ = nullptr;
    CombatStats playerStats_, rivalStats_;
    StatusEffects playerEffects_, rivalEffects_;
    FighterId selected_ = FighterId::Gojo;
    bool isZuko_ = false, finished_ = false;
    void initialize(double width);
    bool redHit_ = false, blueHit_ = false, purpleHit_ = false;
    bool ballHit_ = false, wallHit_ = false, beamHit_ = false;
    unsigned meleeSerial_ = 0;
    double flash_ = 0, lastDamage_ = 0, koAge_ = 0;
    int hits_ = 0;
    void hit(double damage, bool launch = false, double speed = 420.0, const AbilityRules *rules=nullptr);
    void resolveWall(double playerBefore,double rivalBefore);
    void stepStatuses(double dt);
    void separate();
    void melee();
    void gojoEffects(double dt, double redBefore, double purpleBefore);
    void zukoEffects(double ballBefore);
    void remEffects(double dt, double iceBefore);
};
#endif
