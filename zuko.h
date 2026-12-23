#ifndef ZUKO_H
#define ZUKO_H
#include "character.h"
#include "ability.h"
#include "combatdata.h"

struct FireWall {
    static constexpr double riseTime = 0.24, holdTime = 3.0, fadeTime = 0.35;
    bool active = false;
    double x = 0, age = 0;
    void reset() { *this = FireWall{}; }
    void launch(double center) { active = true; x = center; age = 0; }
    void step(double dt) {
        if (active) { age += dt; if (age >= riseTime + holdTime + fadeTime) reset(); }
    }
};

struct DragonBeam {
    static constexpr double growTime = 0.55, holdTime = 0.32, impactTime = 0.48;
    bool active = false;
    double origin = 0, end = 0, age = 0;
    void reset() { *this = DragonBeam{}; }
    double length() const;
    bool impacting() const { return active && age >= growTime; }
    void step(double dt);
};

class Zuko final : public Character {
public:
    static constexpr AbilitySpec fireballSpec{640, 490, 0.45, 0, 0, ForceEffect::None};
    // Future combat integration: not consumed or applied in this prototype.
    inline static constexpr AbilityRules fireballRules{StatusEffect::Burn};
    inline static constexpr AbilityRules wallRules{StatusEffect::Burn};
    const char *name() const override { return "Zuko"; }
    void reset() override;
    void step(double dt) override;
    Frame frame() const override;
    void special1() override;
    void special2() override;
    void ultimate() override;
    const DragonBeam &dragonBeam() const { return beam; }
    const Projectile &fireball() const { return ball; }
    const FireWall &firewall() const { return wall; }
protected:
    double introDuration() const override { return 1.25; }
    double punchDuration() const override { return 0.66; }
    double kickDuration() const override { return 0.84; }
    void stepAbility(double dt) override;
    Frame abilityFrame() const override;
private:
    friend class CombatRound;
    Projectile ball;
    FireWall wall;
    DragonBeam beam;
    bool released = false;
};
#endif
