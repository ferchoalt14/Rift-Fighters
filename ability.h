#ifndef ABILITY_H
#define ABILITY_H
#include <algorithm>
#include <cmath>

// World-space projectile data; no dependency on Qt or a target character.
enum class ForceEffect { None, Repel, Attract };
struct AbilitySpec {
    double speed, range, impactDuration, forceRadius, forceStrength;
    ForceEffect force;
    // Future CombatSystem can query this for each target once per simulation step.
    // No enemy damage or collision is applied in this prototype.
    double targetVelocity(double centerX, double targetX) const {
        const double d = targetX - centerX;
        if (force == ForceEffect::None || std::abs(d) >= forceRadius || std::abs(d) < 0.001) return 0.0;
        const double sign = d > 0 ? 1.0 : -1.0;
        return sign * (force == ForceEffect::Repel ? 1.0 : -1.0) * forceStrength * (1.0-std::abs(d)/forceRadius);
    }
};
enum class ProjectilePhase { Inactive, Flying, Impact };
struct Projectile {
    ProjectilePhase phase = ProjectilePhase::Inactive;
    double x = 0, endX = 0, age = 0;
    void reset() { *this = Projectile{}; }
    void launch(double start, double boundary, const AbilitySpec &spec) {
        x = std::clamp(start, 0.0, boundary);
        endX = std::min(boundary, x + spec.range);
        age = 0; phase = ProjectilePhase::Flying;
    }
    void step(double dt, const AbilitySpec &spec) {
        if (phase == ProjectilePhase::Inactive) return;
        age += dt;
        if (phase == ProjectilePhase::Flying) {
            x = std::min(endX, x + spec.speed*dt);
            if (x >= endX) { phase = ProjectilePhase::Impact; age = 0; }
        } else if (age >= spec.impactDuration) reset();
    }
};
#endif
