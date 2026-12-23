#ifndef COMBATDATA_H
#define COMBATDATA_H
#include <algorithm>
enum class StatusEffect { None, Burn };
struct AbilityRules {
    StatusEffect status = StatusEffect::None;
    double damage = 0, cooldownSeconds = 0, burnDuration = 0, burnDamagePerTick = 0;
    int maxCharges = 1, burnStacks = 0;
};
struct CombatStats {
    double maxHealth = 1000, health = 1000;
    // Meter changes use these methods; automatic gain and consumption are not enabled yet.
    double ultimateEnergy = 0, maxUltimateEnergy = 100;
    void reset() { health = maxHealth; ultimateEnergy = 0; }
    void damage(double amount) { health = std::clamp(health - std::max(0.0, amount), 0.0, maxHealth); }
    void heal(double amount) { health = std::clamp(health + std::max(0.0, amount), 0.0, maxHealth); }
    void changeUltimate(double amount) { ultimateEnergy = std::clamp(ultimateEnergy + amount, 0.0, maxUltimateEnergy); }
    bool defeated() const { return health <= 0; }
};
struct FighterRules { AbilityRules normal, heavy, special1, special2, ultimate; };
// All values are provisional. Cooldowns, charges and status effects are not enforced.
inline constexpr FighterRules gojoRules{{StatusEffect::None,70},{StatusEffect::None,120},
    {StatusEffect::None,200},{StatusEffect::None,140},{StatusEffect::None,900}};
inline constexpr FighterRules zukoRules{{StatusEffect::None,65},{StatusEffect::None,110},
    {StatusEffect::Burn,115},{StatusEffect::Burn,95},{StatusEffect::Burn,550}};
#endif
