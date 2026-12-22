#include "gojoanimation.h"
#include <cstdlib>
#include <iostream>

void check(bool ok, const char *msg) {
    if (!ok) { std::cerr << msg << '\n'; std::exit(1); }
}
void advance(GojoAnimation &a, int ticks) {
    for (int i = 0; i < ticks; ++i) a.step(0.01);
}
int main() {
    using G = GojoAnimation;
    G a;
    check(a.frame() == G::Idle, "initial idle");
    a.jump(); check(a.frame() == G::Jump1, "jump preparation");
    advance(a, 16); check(a.frame() == G::Jump2 && a.height() > 0, "jump rise");
    a.punch(); check(a.state() == G::Airborne, "no action overwrite");
    advance(a, 32); check(a.frame() == G::Jump3 && a.height() > 90, "jump apex");
    advance(a, 34); check(a.frame() == G::Jump2, "jump descent");
    advance(a, 8); check(a.frame() == G::Jump1 && a.height() == 0, "landing");
    advance(a, 20); check(a.frame() == G::Idle, "idle after jump");
    a.setCrouch(true); check(a.frame() == G::Jump1, "crouch transition");
    advance(a, 20); check(a.frame() == G::Kneel, "kneel");
    advance(a, 100); check(a.frame() == G::Kneel, "held crouch");
    a.setCrouch(false); check(a.frame() == G::Jump1, "crouch exit");
    advance(a, 20); check(a.frame() == G::Idle, "idle after crouch");
    a.punch(); check(a.frame() == G::Punch1, "punch prep");
    advance(a, 13); check(a.frame() == G::Punch2, "punch 2");
    advance(a, 12); check(a.frame() == G::Punch3, "punch 3");
    advance(a, 13); check(a.frame() == G::Punch1, "punch recover");
    advance(a, 10); check(a.frame() == G::Idle, "idle after punch");
    a.jump(); advance(a, 30); a.setCrouch(true); advance(a, 100);
    check(a.frame() == G::Kneel && a.height() == 0, "crouch on landing");
    a.reset(); check(a.frame() == G::Idle && a.height() == 0, "reset");
    std::cout << "Animation tests passed\n";
}
