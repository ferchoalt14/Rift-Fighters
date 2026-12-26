#ifndef REM_H
#define REM_H
#include "character.h"
#include "ability.h"
class Rem final : public Character {
public:
    Rem() : Character(SpecialCooldowns::remIce, SpecialCooldowns::remChain) {}
    static constexpr AbilitySpec iceSpec{820,690,.34,0,0,ForceEffect::None};
    static constexpr double oniDuration=8.0, oniSpeed=1.20, oniDamage=1.25, oniAttackRate=1.15, oniResistance=0.90;
    static constexpr double lightRange=165, heavyRange=190, chainRange=505, chainGap=145;
    static constexpr double iceOriginX=130, iceHeight=185;
    const char *name() const override { return "Rem"; }
    void reset() override;
    void step(double dt) override;
    Frame frame() const override;
    bool oni() const { return oniRemaining_>0; }
    double oniRemaining() const { return oniRemaining_; }
    double movementMultiplier() const override { return oni()?oniSpeed:1.0; }
    double damageMultiplier() const override { return oni()?oniDamage:1.0; }
    double incomingDamageMultiplier() const override { return oni()?oniResistance:1.0; }
    void special1() override;
    void special2() override;
    void ultimate() override;
    const Projectile &ice() const { return ice_; }
    double attackAge() const { return elapsed*(oni()?oniAttackRate:1.0); }
protected:
    double introDuration() const override { return 1.05; }
    double punchDuration() const override { return .66/(oni()?oniAttackRate:1.0); }
    double kickDuration() const override { return .84/(oni()?oniAttackRate:1.0); }
    void stepAbility(double) override;
    Frame abilityFrame() const override;
private:
    friend class CombatRound;
    Projectile ice_;
    bool released_=false;
    double oniRemaining_=0;
    double iceDamageMultiplier_=1.0;
};
#endif
