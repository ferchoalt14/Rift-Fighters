#include "../combatround.h"
#include "../zuko.h"
#include "../rem.h"
#include "../ellie.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
void ck(bool ok,const char *s){if(!ok){std::cerr<<s<<'\n';std::exit(1);}}
void advance(Character &c,double sec){for(int i=0;i<int(sec*100+.5);++i)c.step(.01);}
int main(){
    AbilityCharges charges({3,7.5,3.5});
    ck(charges.available()==3&&!charges.recharging(),"initial full");
    ck(charges.consume(),"first spend");charges.step(2);
    ck(charges.consume()&&charges.consume()&&!charges.consume(),"spend all, reject fourth");
    ck(std::abs(charges.remaining()-5.5)<1e-8,"spending again does not reset timer");
    ck(std::abs(charges.progress()-2.0/7.5)<1e-8,"HUD fraction");
    charges.step(5.49);ck(charges.available()==0,"not early");
    charges.step(.01);ck(charges.available()==1&&std::abs(charges.remaining()-3.5)<1e-8,"only first returns");
    charges.step(3.5);ck(charges.available()==2,"second returns separately");
    charges.step(3.5);ck(charges.available()==3&&!charges.recharging(),"full stops timer");
    charges.consume();ck(charges.remaining()==7.5,"new cycle long again");charges.reset();ck(charges.available()==3,"reset full");
    GojoAnimation g;Zuko z;Rem m;Ellie e;
    ck(g.specialCharges(0).maximum()==1&&g.specialCharges(1).maximum()==1,"Gojo charges");
    ck(z.specialCharges(0).maximum()==3&&z.specialCharges(1).maximum()==1,"Zuko charges");
    ck(m.specialCharges(0).maximum()==3&&m.specialCharges(1).maximum()==1,"Rem charges");
    ck(e.specialCharges(0).maximum()==2&&e.specialCharges(1).maximum()==1,"Ellie charges");
    g.setGuard(true);g.special1();ck(g.specialCharges(0).available()==1,"guard does not spend");g.setGuard(false);advance(g,.2);
    g.special1();ck(g.specialCharges(0).available()==0&&g.state()==Character::CastingSpecial1,"cast spends");
    advance(g,2);g.special1();ck(g.state()==Character::Standing,"cooldown rejects cast");
    g.special2();ck(g.specialCharges(1).available()==0&&g.state()==Character::CastingSpecial2,"separate cooldowns");
    advance(g,6);ck(g.specialCharges(0).available()==1,"Gojo first ready");
    z.special1();advance(z,2);z.special1();advance(z,2);z.special1();advance(z,2);
    ck(z.specialCharges(0).available()==0,"three fireball charges spent");z.special1();ck(z.state()==Character::Standing,"fourth fireball denied");
    advance(z,1.5);ck(z.specialCharges(0).available()==1,"fireball first restored");advance(z,3.5);ck(z.specialCharges(0).available()==2,"fireball second restored");
    m.special1();advance(m,2);m.special1();advance(m,2);m.special1();advance(m,2);ck(m.specialCharges(0).available()==0,"three ice casts");
    CombatRound round;round.start(g,z,m,e,FighterId::Ellie,FighterId::Gojo,2400);auto stepRound=[&](double sec){for(int i=0;i<int(sec*100+.5);++i)round.step(.01);};stepRound(1.5);e.special1();stepRound(1.5);e.special1();stepRound(1.5);ck(e.specialCharges(0).available()==0,"two bottle casts");e.special1();ck(e.state()==Character::Standing,"third bottle rejected");
    e.reset();e.setMovement(false,true);for(int i=0;i<200;++i){e.step(.01);auto f=e.frame();ck(f==Character::Walk1||f==Character::Walk2||f==Character::Walk3||f==Character::Walk4,"walk only new 4 frames");}
    e.setMovement(true,false);for(int i=0;i<100;++i){e.step(.01);auto f=e.frame();ck(f>=Character::BackingUp1&&f<=Character::BackingUp4,"back only new 4 frames");}
    std::cout<<"Sequential recharge and Ellie movement passed\n";
}
