#include "../gojoanimation.h"
#include "../stage.h"
#include <array>
#include <type_traits>
#include <cmath>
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
    check(a.position() == G::startX && a.cameraTarget() == 0, "initial position and camera");
    a.setMovement(false, true);
    check(a.state() == G::Walking && a.frame() == G::BackingUp3, "walk intro");
    advance(a, 12); check(a.frame() == G::Walk1 && a.position() > G::startX, "first walk frame");
    advance(a, 12); check(a.frame() == G::Walk2, "second walk frame");
    advance(a, 12); check(a.frame() == G::Walk3, "third walk frame");
    advance(a, 11); check(a.frame() == G::Walk4, "fourth walk frame");
    advance(a, 120); check(a.cameraTarget() > 0 && a.cameraTarget() < G::worldWidth-G::viewportWidth, "scrolling camera");
    const double before = a.position();
    a.setMovement(false, false); advance(a, 30);
    check(a.frame() == G::Idle && a.position() == before, "stop on release");
    a.setMovement(true, false); check(a.frame() == G::BackingUp1, "back first frame");
    advance(a, 14); check(a.frame() == G::BackingUp2 && a.position() < before, "back second frame");
    advance(a, 13); check(a.frame() == G::BackingUp3, "back third frame");
    advance(a, 13); check(a.frame() == G::BackingUp4, "back fourth frame");
    a.setMovement(true, true); check(a.frame() == G::Idle, "opposite keys cancel");
    a.setMovement(false, true); advance(a, 2000);
    check(a.position() == G::maxX && a.frame() == G::Idle && a.cameraTarget() == G::worldWidth-G::viewportWidth, "right boundary");
    a.setMovement(true, false); advance(a, 2000);
    check(a.position() == G::minX && a.frame() == G::Idle && a.cameraTarget() == 0, "left boundary");
    a.reset(); a.setMovement(false, true); advance(a, 20);
    a.setCrouch(true); const double crouchX = a.position(); advance(a, 30);
    check(a.frame() == G::Kneel && a.position() == crouchX, "crouch interrupts walk");
    a.setCrouch(false); advance(a, 20); check(a.state() == G::Walking && a.position() > crouchX, "resume walk after crouch");
    a.jump(); const double jumpX = a.position(); advance(a, 30);
    check(a.state() == G::Airborne && a.position() == jumpX, "vertical jump from walk");
    advance(a, 100); check(a.state() == G::Walking, "resume walk after landing");
    a.punch(); const double punchX = a.position(); advance(a, 25);
    check(a.frame() == G::Punch3 && a.position() == punchX, "punch from walk");
    advance(a, 30); check(a.state() == G::Walking, "resume walk after punch");
    a.reset(); check(a.position() == G::startX && a.frame() == G::Idle, "reset clears movement");
    a.setGuard(true); check(a.frame() == G::Guard1, "guard entry");
    advance(a, 15); check(a.frame() == G::Guard2, "guard hold");
    a.kick(); a.punch(); a.castRed(); a.jump();
    check(a.state() == G::Guarding, "guard prevents actions");
    a.setMovement(false, true); const double guardX = a.position(); advance(a, 20);
    check(a.position() == guardX, "no movement during guard");
    a.setGuard(false); check(a.frame() == G::Guard1, "guard exit");
    advance(a, 20); check(a.state() == G::Walking, "resume walk after guard");
    a.reset(); a.kick(); check(a.frame() == G::Kick1, "kick preparation");
    advance(a, 15); check(a.frame() == G::Kick2, "kick second frame");
    advance(a, 15); check(a.frame() == G::Kick3, "kick third frame");
    advance(a, 40); check(a.frame() == G::Idle, "kick recovery");
    a.castRed(); check(a.frame() == G::Red1 && a.redState() == G::RedInactive, "Red preparation");
    advance(a, 15); check(a.frame() == G::Red2, "Red second frame");
    advance(a, 15); check(a.frame() == G::Red3, "Red third frame");
    advance(a, 15); check(a.frame() == G::Red4 && a.redState() == G::RedInactive, "Red fourth frame before launch");
    advance(a, 15); check(a.redState() == G::RedFlying, "Red launch after preparation");
    const double redStart = a.redX(); advance(a, 25);
    check(a.redState() == G::RedFlying && a.redX() > redStart && a.state() == G::Standing, "Red independent travel");
    a.castRed(); check(a.state() == G::Standing, "no duplicate Red");
    advance(a, 40); check(a.redState() == G::RedImpact, "Red range impact");
    const double redImpact = a.redX(); advance(a, 10); check(a.redX() == redImpact, "impact fixed world position");
    advance(a, 50); check(a.redState() == G::RedInactive, "impact ends");
    a.castRed(); advance(a, 60); a.reset(); check(a.redState() == G::RedInactive, "reset clears projectile");
    a.testHit(false); check(a.frame() == G::Hitted1, "light reaction starts");
    advance(a, 16); check(a.frame() == G::Hitted2, "light reaction second frame");
    advance(a, 20); check(a.frame() == G::Idle && a.position() == G::startX, "light reaction ends without launch");
    a.testHit(true); check(a.frame() == G::Hitted1, "launch preparation");
    advance(a, 24); check(a.frame() == G::Air1 && a.height() > 0, "launch initial flight");
    advance(a, 25); check(a.frame() == G::Air2 && a.position() < G::startX, "horizontal flight");
    a.testHit(true); check(a.state() == G::Knockback, "launch not restarted");
    advance(a, 48); check(a.frame() == G::Ground && a.height() == 0, "land on ground");
    advance(a, 55); check(a.frame() == G::GetUp1, "get up first");
    advance(a, 25); check(a.frame() == G::GetUp2, "get up second");
    advance(a, 25); check(a.frame() == G::GetUp3, "get up third");
    advance(a, 30); check(a.frame() == G::Idle && a.position() >= G::minX, "recover to idle at legal position");
    a.setMovement(false,true); advance(a,2000); a.setMovement(false,false);
    a.castRed(); advance(a, 65); check(a.redState() == G::RedImpact && a.redX() <= G::worldWidth, "Red stops at arena boundary");
    a.reset();
    static_assert(std::is_base_of<Character,G>::value, "Gojo must inherit Character");
    Character &fighter = a;
    fighter.special2();
    check(a.frame()==G::Blue1 && a.blueProjectile().phase==ProjectilePhase::Inactive,"Blue first frame");
    advance(a,15); check(a.frame()==G::Blue2,"Blue second frame");
    advance(a,15); check(a.frame()==G::Blue3,"Blue third frame");
    advance(a,15); check(a.frame()==G::Blue4,"Blue fourth frame");
    advance(a,15); check(a.blueProjectile().phase==ProjectilePhase::Flying,"Blue launches");
    double bx=a.blueProjectile().x; advance(a,30);
    check(a.blueProjectile().x>bx && a.state()==G::Standing,"Blue moves independently");
    advance(a,45); check(a.blueProjectile().phase==ProjectilePhase::Impact,"Blue impact");
    advance(a,70); check(a.blueProjectile().phase==ProjectilePhase::Inactive,"Blue expires");
    check(G::redSpec.targetVelocity(100,150)>0 && G::redSpec.targetVelocity(100,50)<0,"Red repel both sides");
    check(G::blueSpec.targetVelocity(100,150)<0 && G::blueSpec.targetVelocity(100,50)>0,"Blue attract both sides");
    check(G::blueSpec.targetVelocity(100,1000)==0 && G::purpleSpec.targetVelocity(100,150)==0,"Force radius and none");
    for (const auto &stage : stages) {
        a.setArenaWidth(stage.worldWidth(540)); a.reset();
        check(stage.displayWidthA(540)>960 && stage.displayWidthB(540)>960,"full stage aspect ratio");
        check(std::abs(stage.displayWidthA(540)/540-stage.widthA/double(stage.heightA))<1e-9,"aspect ratio A");
        check(std::abs(stage.displayWidthB(540)/540-stage.widthB/double(stage.heightB))<1e-9,"aspect ratio B");
        check(stage.groundFraction>0.8 && stage.groundFraction<1.0,"valid floor");
        fighter.ultimate();
        check(a.frame()==G::Ultimate1,"ultimate starts through base interface");
        std::array<bool,12> seen{};
        for (int i=0;i<237;++i) {
            auto f=a.frame();
            if(f>=G::Ultimate1 && f<=G::Ultimate12) seen[f-G::Ultimate1]=true;
            if (f>=G::Ultimate1 && f<G::Ultimate12) check(a.purpleProjectile().phase==ProjectilePhase::Inactive,"no premature Purple");
            a.step(0.01);
        }
        for(bool v:seen) check(v,"all 12 ultimate frames");
        check(a.purpleProjectile().phase==ProjectilePhase::Flying,"Purple launched");
        const double px=a.purpleProjectile().x;
        advance(a,40); check(a.purpleProjectile().x>px,"Purple independent movement");
        a.castPurple(); check(a.state()==G::Standing,"no duplicate ultimate while projectile active");
        advance(a,300); check(a.purpleProjectile().phase==ProjectilePhase::Inactive,"Purple expires after full map");
        a.setMovement(false,true); advance(a,2000);
        check(a.position()==a.rightLimit() && std::abs(a.cameraTarget()-(a.arenaWidth()-G::viewportWidth))<1e-8,"stage right bound");
        a.setMovement(false,false); a.castPurple(); advance(a,250);
        check(a.purpleProjectile().x<=a.arenaWidth()-35 && a.purpleProjectile().phase!=ProjectilePhase::Inactive,"Purple boundary");
        a.reset(); check(a.purpleProjectile().phase==ProjectilePhase::Inactive,"reset clears ultimate");
        a.setMovement(true,false); advance(a,2000); check(a.position()==G::minX && a.cameraTarget()==0,"stage left bound");
        a.reset(); a.setGuard(true); a.ultimate(); check(a.state()==G::GuardEnter,"guard blocks ultimate");
    }
    std::cout << "Movement, guard, reactions, Red, Blue, Purple, force hooks and 13 stages passed\n";
}
