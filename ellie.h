#ifndef ELLIE_H
#define ELLIE_H
#include "character.h"
#include <array>
class Ellie final : public Character {
public:
    Ellie() : Character(SpecialCooldowns::ellieMolotov, SpecialCooldowns::ellieArrow) {}
    enum class EffectKind { Arrow, ExplosiveArrow, Molotov };
    struct Shot {
        EffectKind kind=EffectKind::Arrow;
        bool active=false, impact=false;
        double x=0, height=0, age=0, traveled=0, direction=1;
    };
    static constexpr double arrowSpeed=760, arrowRange=720, bottleSpeed=410, bottleFlight=.85;
    static constexpr double shotHeight=185, fireDuration=3.0, fireRadius=95;
    const char *name() const override { return "Ellie"; }
    void reset() override;
    void step(double dt) override;
    Frame frame() const override;
    void special1() override;
    void special2() override;
    void ultimate() override;
    const std::array<Shot,3>& shots() const {return shots_;}
    double fireX() const {return fireX_;}
    double fireRemaining() const {return fireRemaining_;}
    bool smokeHidden() const {return current==CastingUltimate && elapsed>=.60 && elapsed<.84;}
protected:
    double introDuration() const override {return 1.25;}
    double punchDuration() const override {return 1.0;}
    double kickDuration() const override {return .66;}
    void stepAbility(double) override;
    Frame abilityFrame() const override;
private:
    friend class CombatRound;
    std::array<Shot,3> shots_{};
    unsigned releasedSerial_=0;
    double fireX_=0, fireRemaining_=0;
    bool fireContact_=false;
    void release(EffectKind kind);
};
#endif
