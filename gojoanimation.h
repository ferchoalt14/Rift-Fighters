#ifndef GOJOANIMATION_H
#define GOJOANIMATION_H
#include "character.h"
#include "ability.h"

class GojoAnimation final : public Character {
public:
    GojoAnimation() : Character(SpecialCooldowns::gojoRed, SpecialCooldowns::gojoBlue) {}
    static constexpr Frame Red1 = Special1Frame1, Red2 = Special1Frame2, Red3 = Special1Frame3, Red4 = Special1Frame4;
    static constexpr Frame Blue1 = Special2Frame1, Blue2 = Special2Frame2, Blue3 = Special2Frame3, Blue4 = Special2Frame4;
    static constexpr State CastingRed = CastingSpecial1;
    using RedState = ProjectilePhase;
    static constexpr RedState RedInactive = RedState::Inactive, RedFlying = RedState::Flying, RedImpact = RedState::Impact;
    inline static constexpr AbilitySpec redSpec{690,400,0.48,210,420,ForceEffect::Repel};
    inline static constexpr AbilitySpec blueSpec{650,420,0.65,260,380,ForceEffect::Attract};
    inline static constexpr AbilitySpec purpleSpec{1040,100000,0.52,0,0,ForceEffect::None};
    const char *name() const override { return "Satoru Gojo"; }
    void reset() override;
    Frame frame() const override;
    void step(double dt) override;
    void special1() override { castRed(); }
    void special2() override { castBlue(); }
    void ultimate() override { castPurple(); }
    void castRed();
    void castBlue();
    void castPurple();
    RedState redState() const { return red.phase; }
    double redX() const { return red.x; }
    double redAge() const { return red.age; }
    const Projectile &blueProjectile() const { return blue; }
    const Projectile &purpleProjectile() const { return purple; }
protected:
    void stepAbility(double dt) override;
    Frame abilityFrame() const override;
private:
    friend class CombatRound;
    Projectile red, blue, purple;
    bool released = false;
    void startCast(State next, const Projectile &p);
};
#endif
