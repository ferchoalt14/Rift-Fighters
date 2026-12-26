#ifndef CHARACTER_H
#define CHARACTER_H
#include "cooldown.h"

class Character
{
public:
    enum Frame { Idle, Jump1, Jump2, Jump3, Kneel, Punch1, Punch2, Punch3,
                 Walk1, Walk2, Walk3, BackingUp1, BackingUp2, BackingUp3, BackingUp4, Guard1, Guard2, Kick1, Kick2, Kick3, Special1Frame1, Special1Frame2, Special1Frame3, Special1Frame4,
                 Hitted1, Hitted2, Air1, Air2, Ground, GetUp1, GetUp2, GetUp3, Special2Frame1, Special2Frame2, Special2Frame3, Special2Frame4,
                 Ultimate1, Ultimate2, Ultimate3, Ultimate4, Ultimate5, Ultimate6, Ultimate7, Ultimate8, Ultimate9, Ultimate10, Ultimate11, Ultimate12, Walk4, Walk5, Punch4, Punch5, Punch6, Kick4, Kick5, Kick6, Kick7, BackingUp5, Jump4, Jump5, Intro1, Intro2, HardHit, Ground2, Win1, Win2, Win3, Lose1, Lose2, Lose3, Lose4, Lose5, Walk6, BackingUp6, Jump6, Jump7, Special1Frame5, Special2Frame5, Special2Frame6, Crouch1, Crouch2, Crouch3, Crouch4, Crouch5, Air3, Ground3, GroundImpact, Intro3, ExtraPunch7, ExtraPunch8, ExtraPunch9, ExtraPunch10, ExtraUltimate13, ExtraIntro4, ExtraIntro5, ExtraGuard3, ExtraHitted3, ExtraGround4, FrameCount };
    enum State { Standing, JumpPrep, Airborne, Landing, CrouchEnter, Crouched,
                 CrouchExit, Punching, Walking, BackingUp, GuardEnter, Guarding, GuardExit, Kicking,
                 CastingSpecial1, HitReact, LaunchPrep, Knockback, Downed, Recovering, CastingSpecial2, CastingUltimate, Introducing, Celebrating, Defeated };

    static constexpr double worldWidth = 2400.0;
    static constexpr double viewportWidth = 960.0;
    static constexpr double minX = 145.0;
    static constexpr double maxX = worldWidth - minX;
    static constexpr double startX = 350.0;

    Character(CooldownSpec first = {}, CooldownSpec second = {}) : special1Charges_(first), special2Charges_(second) {}
    const AbilityCharges &specialCharges(int slot) const { return slot==0 ? special1Charges_ : special2Charges_; }
    virtual ~Character() = default;
    virtual void reset();
    void setArenaWidth(double width);
    void setFacingLeft(bool value) { facingLeft_ = value; }
    bool facingLeft() const { return facingLeft_; }
    void beginRound();
    void place(double position);
    void receiveHit(bool launch, double horizontalVelocity = -420.0);
    void finishRound(bool won);
    double stateAge() const { return elapsed; }
    unsigned actionSerial() const { return serial; }
    void testResult(bool won);
    double arenaWidth() const { return arenaWidth_; }
    double rightLimit() const { return arenaWidth_ - minX; }
    virtual const char *name() const = 0;
    virtual bool supportsCombatActions() const { return true; }
    virtual double movementMultiplier() const { return 1.0; }
    void setStatusMovementFactor(double factor) { statusMovementFactor_ = factor; }
    double effectiveMovementMultiplier() const { return movementMultiplier()*statusMovementFactor_; }
    virtual double damageMultiplier() const { return 1.0; }
    virtual double incomingDamageMultiplier() const { return 1.0; }
    virtual void special1() = 0;
    virtual void special2() = 0;
    virtual void ultimate() = 0;
    void jump();
    void punch();
    void kick();
    void setGuard(bool down);
    void testHit(bool launch);
    void setCrouch(bool down);
    void setMovement(bool left, bool right);
    virtual void step(double dt);
    virtual Frame frame() const;
    State state() const { return current; }
    double height() const { return y; }
    double position() const { return x; }
    double cameraTarget() const;
protected:
    virtual double introDuration() const { return 0.85; }
    virtual double punchDuration() const { return 0.43; }
    virtual double kickDuration() const { return 0.62; }
    virtual void stepAbility(double dt) = 0;
    virtual Frame abilityFrame() const = 0;
    void enter(State next);
    bool startSpecial(State next);
    void resumeGround();
    bool canStartAction() const;
    State current = Standing;
    double elapsed = 0.0;
    double x = startX;
    double y = 0.0;
    double velocity = 0.0;
    bool guardHeld = false;
    bool crouchHeld = false;
    bool leftHeld = false;
    bool rightHeld = false;
    double arenaWidth_ = worldWidth;
    double knockbackSpeed = -420.0;
    double statusMovementFactor_ = 1.0;
    bool resultLocked = false;
    bool facingLeft_ = false;
    unsigned serial = 0;
private:
    AbilityCharges special1Charges_, special2Charges_;
};

#endif
