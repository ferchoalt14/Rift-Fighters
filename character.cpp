#include "character.h"
#include <algorithm>

namespace {
constexpr double prepDuration = 0.12;
constexpr double landingDuration = 0.10;
constexpr double crouchTransition = 0.11;
constexpr double punchDuration = 0.43;
constexpr double jumpVelocity = 600.0;
constexpr double gravity = 1600.0;
constexpr double walkSpeed = 235.0;
constexpr double backSpeed = 175.0;
constexpr double walkIntro = 0.10;
constexpr double walkFrameDuration = 0.115;
constexpr double backFrameDuration = 0.13;
}

void Character::reset()
{
    current = Standing;
    elapsed = y = velocity = 0.0;
    x = startX;
    crouchHeld = leftHeld = rightHeld = guardHeld = false;
}

void Character::setArenaWidth(double width)
{
    arenaWidth_ = std::max(viewportWidth, width);
    x = std::clamp(x, minX, rightLimit());
}

void Character::enter(State next)
{
    current = next;
    elapsed = 0.0;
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
    else if (leftHeld && !rightHeld && x > minX) next = BackingUp;
    else if (rightHeld && !leftHeld && x < rightLimit()) next = Walking;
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
    if (canStartAction() && !crouchHeld && !guardHeld)
        enter(Punching);
}

void Character::kick()
{
    if (canStartAction() && !crouchHeld && !guardHeld) enter(Kicking);
}

void Character::setGuard(bool down)
{
    guardHeld = down;
    if (down && (canStartAction() || current == GuardExit)) enter(GuardEnter);
    else if (!down && (current == GuardEnter || current == Guarding)) enter(GuardExit);
}

void Character::testHit(bool launch)
{
    if (current == LaunchPrep || current == Knockback || current == Downed || current == Recovering) return;
    y = velocity = 0.0;
    enter(launch ? LaunchPrep : HitReact);
}

void Character::setCrouch(bool down)
{
    crouchHeld = down;
    if (down && (canStartAction() || current == CrouchExit))
        enter(CrouchEnter);
    else if (!down && (current == Crouched || current == CrouchEnter))
        enter(CrouchExit);
}

void Character::step(double dt)
{
    dt = std::clamp(dt, 0.0, 0.05);
    elapsed += dt;
    switch (current) {
    case Standing:
        resumeGround();
        break;
    case Walking:
        x = std::min(rightLimit(), x + walkSpeed * dt);
        resumeGround();
        break;
    case BackingUp:
        x = std::max(minX, x - backSpeed * dt);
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
        if (elapsed >= punchDuration) resumeGround();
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
        if (elapsed >= 0.62) resumeGround();
        break;
    case CastingSpecial1: case CastingSpecial2: case CastingUltimate:
        stepAbility(dt);
        break;
    case HitReact:
        if (elapsed >= 0.28) resumeGround();
        break;
    case LaunchPrep:
        if (elapsed >= 0.20) { velocity = 580.0; enter(Knockback); }
        break;
    case Knockback:
        x = std::max(minX, x - 420.0 * dt);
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
    case JumpPrep: case Landing: case CrouchEnter: case CrouchExit:
        return Jump1;
    case Airborne:
        if (velocity > 280.0 || velocity < -280.0) return Jump2;
        return Jump3;
    case Crouched:
        return Kneel;
    case Walking: {
        if (elapsed < walkIntro) return BackingUp3;
        constexpr Frame sequence[] = {Walk1, Walk2, Walk3, Walk4};
        return sequence[static_cast<int>((elapsed - walkIntro) / walkFrameDuration) % 4];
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
