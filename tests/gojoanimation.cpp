#include "gojoanimation.h"
#include <algorithm>

namespace {
constexpr double prepDuration = 0.12;
constexpr double landingDuration = 0.10;
constexpr double crouchTransition = 0.11;
constexpr double punchDuration = 0.43;
constexpr double jumpVelocity = 600.0;
constexpr double gravity = 1600.0;
}

void GojoAnimation::reset()
{
    current = Standing;
    elapsed = y = velocity = 0.0;
    crouchHeld = false;
}

void GojoAnimation::enter(State next)
{
    current = next;
    elapsed = 0.0;
}

void GojoAnimation::jump()
{
    if (current == Standing && !crouchHeld)
        enter(JumpPrep);
}

void GojoAnimation::punch()
{
    if (current == Standing && !crouchHeld)
        enter(Punching);
}

void GojoAnimation::setCrouch(bool down)
{
    crouchHeld = down;
    if (down && (current == Standing || current == CrouchExit))
        enter(CrouchEnter);
    else if (!down && (current == Crouched || current == CrouchEnter))
        enter(CrouchExit);
}

void GojoAnimation::step(double dt)
{
    dt = std::clamp(dt, 0.0, 0.05);
    elapsed += dt;
    switch (current) {
    case Standing:
        if (crouchHeld) enter(CrouchEnter);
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
            if (crouchHeld) enter(Crouched);
            else enter(Standing);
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
        else if (elapsed >= crouchTransition) enter(Standing);
        break;
    case Punching:
        if (elapsed >= punchDuration) {
            if (crouchHeld) enter(CrouchEnter);
            else enter(Standing);
        }
        break;
    }
}

GojoAnimation::Frame GojoAnimation::frame() const
{
    switch (current) {
    case JumpPrep: case Landing: case CrouchEnter: case CrouchExit:
        return Jump1;
    case Airborne:
        if (velocity > 280.0 || velocity < -280.0) return Jump2;
        return Jump3;
    case Crouched:
        return Kneel;
    case Punching:
        if (elapsed < 0.11) return Punch1;
        if (elapsed < 0.23) return Punch2;
        if (elapsed < 0.35) return Punch3;
        return Punch1;
    default:
        return Idle;
    }
}
