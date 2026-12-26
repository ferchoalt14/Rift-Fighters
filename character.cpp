#include "character.h"
#include <algorithm>

namespace {
constexpr double prepDuration = 0.12;
constexpr double landingDuration = 0.10;
constexpr double crouchTransition = 0.11;
constexpr double jumpVelocity = 600.0;
constexpr double gravity = 1600.0;
constexpr double walkSpeed = 210.0;
constexpr double backSpeed = 175.0;
constexpr double walkFrameDuration = 0.12;
constexpr double backFrameDuration = 0.13;
}

void Character::reset()
{
    current = Standing;
    special1Charges_.reset(); special2Charges_.reset();
    statusMovementFactor_ = 1.0;
    resultLocked = false; knockbackSpeed = -420.0; ++serial;
    elapsed = y = velocity = 0.0;
    x = startX;
    crouchHeld = leftHeld = rightHeld = guardHeld = false;
}

void Character::beginRound() { reset(); enter(Introducing); }
void Character::place(double position) { x = std::clamp(position, minX, rightLimit()); }
void Character::finishRound(bool won) { testResult(won); resultLocked = true; }
void Character::receiveHit(bool launch, double horizontalVelocity) {
    if (resultLocked || current == Introducing) return;
    if (!launch && (current == Knockback || current == LaunchPrep || current == Downed || current == Recovering)) return;
    knockbackSpeed = horizontalVelocity;
    y = velocity = 0.0;
    enter(launch ? LaunchPrep : HitReact);
}

void Character::testResult(bool won) {
    const double oldX = x;
    reset(); x = oldX; enter(won ? Celebrating : Defeated);
}

void Character::setArenaWidth(double width)
{
    arenaWidth_ = std::max(viewportWidth, width);
    x = std::clamp(x, minX, rightLimit());
}

void Character::enter(State next)
{
    current = next;
    ++serial;
    elapsed = 0.0;
}

bool Character::startSpecial(State next)
{
    if (!canStartAction() || guardHeld || crouchHeld) return false;
    if (next != CastingSpecial1 && next != CastingSpecial2) return false;
    auto &charges = next==CastingSpecial1 ? special1Charges_ : special2Charges_;
    if (!charges.consume()) return false;
    enter(next); return true;
}

bool Character::canStartAction() const
{
    return current == Standing || current == Walking || current == BackingUp;
}

void Character::resumeGround()
{
    State next = Standing;
    if (guardHeld) next = GuardEnter;
    else if (crouchHeld) next = CrouchEnter;
    else if (leftHeld && !rightHeld && x > minX) next = facingLeft_ ? Walking : BackingUp;
    else if (rightHeld && !leftHeld && x < rightLimit()) next = facingLeft_ ? BackingUp : Walking;
    if (current != next) enter(next);
}

void Character::setMovement(bool left, bool right)
{
    leftHeld = left;
    rightHeld = right;
    if (canStartAction()) resumeGround();
}

double Character::cameraTarget() const
{
    return std::clamp(x - viewportWidth / 2.0, 0.0, arenaWidth_ - viewportWidth);
}

void Character::jump()
{
    if (canStartAction() && !crouchHeld && !guardHeld)
        enter(JumpPrep);
}

void Character::punch()
{
    if (!supportsCombatActions()) return;
    if (canStartAction() && !crouchHeld && !guardHeld)
        enter(Punching);
}

void Character::kick()
{
    if (!supportsCombatActions()) return;
    if (canStartAction() && !crouchHeld && !guardHeld) enter(Kicking);
}

void Character::setGuard(bool down)
{
    if (!supportsCombatActions()) return;
    guardHeld = down;
    if (down && (canStartAction() || current == GuardExit)) enter(GuardEnter);
    else if (!down && (current == GuardEnter || current == Guarding)) enter(GuardExit);
}

void Character::testHit(bool launch)
{
    if (current == Introducing || current == Celebrating || current == Defeated || current == LaunchPrep || current == Knockback || current == Downed || current == Recovering) return;
    receiveHit(launch,launch?-420.0:0.0);
}

void Character::setCrouch(bool down)
{
    if (!supportsCombatActions()) return;
    crouchHeld = down;
    if (down && (canStartAction() || current == CrouchExit))
        enter(CrouchEnter);
    else if (!down && (current == Crouched || current == CrouchEnter))
        enter(CrouchExit);
}

void Character::step(double dt)
{
    dt = std::clamp(dt, 0.0, 0.05);
    if (!resultLocked && current != Introducing) { special1Charges_.step(dt); special2Charges_.step(dt); }
    elapsed += dt;
    switch (current) {
    case Introducing:
        if (elapsed >= introDuration()) resumeGround();
        break;
    case Celebrating: case Defeated:
        if (!resultLocked && elapsed >= 2.6) resumeGround();
        break;
    case Standing:
        resumeGround();
        break;
    case Walking:
        place(x + (facingLeft_?-1.0:1.0) * walkSpeed * effectiveMovementMultiplier() * dt);
        resumeGround();
        break;
    case BackingUp:
        place(x + (facingLeft_?1.0:-1.0) * backSpeed * effectiveMovementMultiplier() * dt);
        resumeGround();
        break;
    case JumpPrep:
        if (elapsed >= prepDuration) {
            velocity = jumpVelocity;
            enter(Airborne);
        }
        break;
    case Airborne:
        y += velocity * dt - 0.5 * gravity * dt * dt;
        velocity -= gravity * dt;
        if (y <= 0.0 && velocity < 0.0) {
            y = velocity = 0.0;
            enter(Landing);
        }
        break;
    case Landing:
        if (elapsed >= landingDuration) {
            resumeGround();
        }
        break;
    case CrouchEnter:
        if (!crouchHeld) enter(CrouchExit);
        else if (elapsed >= crouchTransition) enter(Crouched);
        break;
    case Crouched:
        if (!crouchHeld) enter(CrouchExit);
        break;
    case CrouchExit:
        if (crouchHeld) enter(CrouchEnter);
        else if (elapsed >= crouchTransition) resumeGround();
        break;
    case Punching:
        if (elapsed >= punchDuration()) resumeGround();
        break;
    case GuardEnter:
        if (!guardHeld) enter(GuardExit);
        else if (elapsed >= 0.12) enter(Guarding);
        break;
    case Guarding:
        if (!guardHeld) enter(GuardExit);
        break;
    case GuardExit:
        if (guardHeld) enter(GuardEnter);
        else if (elapsed >= 0.12) resumeGround();
        break;
    case Kicking:
        if (elapsed >= kickDuration()) resumeGround();
        break;
    case CastingSpecial1: case CastingSpecial2: case CastingUltimate:
        stepAbility(dt);
        break;
    case HitReact:
        if (elapsed < .20) place(x + knockbackSpeed * .20 * dt);
        if (elapsed >= 0.28) resumeGround();
        break;
    case LaunchPrep:
        if (elapsed >= 0.20) { velocity = 580.0; enter(Knockback); }
        break;
    case Knockback:
        place(x + knockbackSpeed * effectiveMovementMultiplier() * dt);
        y += velocity * dt - 0.5 * gravity * dt * dt;
        velocity -= gravity * dt;
        if (y <= 0.0 && velocity < 0.0) { y = velocity = 0.0; enter(Downed); }
        break;
    case Downed:
        if (elapsed >= 0.52) enter(Recovering);
        break;
    case Recovering:
        if (elapsed >= 0.72) resumeGround();
        break;
    }
}

Character::Frame Character::frame() const
{
    switch (current) {
    case Introducing: return Intro1;
    case Celebrating: case Defeated: return Idle;
    case JumpPrep: case Landing: case CrouchEnter: case CrouchExit:
        return Jump1;
    case Airborne:
        if (velocity > 280.0 || velocity < -280.0) return Jump2;
        return Jump3;
    case Crouched:
        return Kneel;
    case Walking: {
        // Walk1 es el paso intermedio: va antes de cada par de zancadas.
        constexpr Frame sequence[] = {Walk1, Walk2, Walk3, Walk1, Walk4, Walk5};
        return sequence[static_cast<int>(elapsed / walkFrameDuration) % 6];
    }
    case BackingUp: {
        constexpr Frame sequence[] = {BackingUp1, BackingUp2, BackingUp3, BackingUp4};
        return sequence[static_cast<int>(elapsed / backFrameDuration) % 4];
    }
    case Punching:
        if (elapsed < 0.11) return Punch1;
        if (elapsed < 0.23) return Punch2;
        if (elapsed < 0.35) return Punch3;
        return Punch1;
    case GuardEnter: case GuardExit: return Guard1;
    case Guarding: return Guard2;
    case Kicking:
        if (elapsed < 0.12) return Kick1;
        if (elapsed < 0.25) return Kick2;
        if (elapsed < 0.46) return Kick3;
        return Kick2;
    case CastingSpecial1: case CastingSpecial2: case CastingUltimate:
        return abilityFrame();
    case HitReact: return elapsed < 0.14 ? Hitted1 : Hitted2;
    case LaunchPrep: return elapsed < 0.09 ? Hitted1 : Hitted2;
    case Knockback: return elapsed < 0.18 ? Air1 : Air2;
    case Downed: return Ground;
    case Recovering:
        if (elapsed < 0.24) return GetUp1;
        if (elapsed < 0.48) return GetUp2;
        return GetUp3;
    default:
        return Idle;
    }
}
