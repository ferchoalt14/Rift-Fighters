#ifndef REM_H
#define REM_H
#include "character.h"
class Rem final : public Character {
public:
    const char *name() const override { return "Rem"; }
    Frame frame() const override;
    bool supportsCombatActions() const override { return false; }
    void special1() override {}
    void special2() override {}
    void ultimate() override {}
protected:
    void stepAbility(double) override { resumeGround(); }
    Frame abilityFrame() const override { return Idle; }
};
#endif
