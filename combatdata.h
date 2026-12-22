#ifndef COMBATDATA_H
#define COMBATDATA_H
// Configuration hooks for a future CombatSystem. No damage, cooldown, charges,
// health, or status processing is enabled yet. Values remain unconfigured.
enum class StatusEffect { None, Burn };
struct AbilityRules {
    StatusEffect status = StatusEffect::None;
    double damage = 0, cooldownSeconds = 0, burnDuration = 0, burnDamagePerTick = 0;
    int maxCharges = 1, burnStacks = 0;
};
struct CombatStats {
    double maxHealth = 100, health = 100;
};
#endif
