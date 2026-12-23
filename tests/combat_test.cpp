#include "../combatround.h"
#include "../meterdisplay.h"
#include <cstdlib>
#include <iostream>
#include <cmath>
void check(bool v,const char *s) { if(!v){std::cerr<<s<<'\n';std::exit(1);} }
void advance(CombatRound &r,double seconds) { for(int i=0;i<int(seconds*100+.5);++i) r.step(.01); }
int main(){
 GojoAnimation g; Zuko z; CombatRound r;
 auto start=[&](bool useZuko=false){r.start(g,z,useZuko,2400);check(r.player().state()==Character::Introducing&&r.rival().state()==Character::Introducing,"intro both");advance(r,1.4);};
 start(); check(&r.player()==&g&&&r.rival()==&z,"selection"); double rx=z.position(); advance(r,1);check(z.position()==rx,"idle dummy");
 g.punch();advance(r,.6);check(r.rivalStats().health==1000,"miss");g.place(z.position()-120);g.punch();advance(r,.5);check(r.rivalStats().health==930,"one normal damage");g.kick();advance(r,.8);check(r.rivalStats().health==810,"one heavy damage");
 start();g.place(z.position()-380);rx=z.position();g.special1();advance(r,1.2);check(r.rivalStats().health==800,"red damage");advance(r,.7);check(z.position()>rx+200,"red launch away");
 start();g.place(z.position()-380);rx=z.position();g.special2();advance(r,1.2);check(r.rivalStats().health==860&&z.position()<rx-80,"blue pulls and damages");advance(r,.8);check(r.rivalStats().health==860,"blue no repeat");
 start();g.ultimate();advance(r,3);check(r.rivalStats().health==100,"purple 90 percent");check(g.purpleProjectile().phase==ProjectilePhase::Flying,"purple pierces");advance(r,3);g.ultimate();advance(r,6);check(r.ended()&&r.resultsShown()&&r.rivalStats().health==0,"ko");check(g.state()==Character::Celebrating&&z.state()==Character::Defeated,"result poses");advance(r,4);check(z.state()==Character::Defeated,"result locked");
 start(true);check(&r.player()==&z&&&r.rival()==&g,"reverse selection");z.place(g.position()-380);z.special1();advance(r,1.4);check(r.rivalStats().health==885,"fireball");z.place(g.position()-135);z.special2();advance(r,4);check(r.rivalStats().health==790,"wall once");z.place(g.position()-380);z.ultimate();advance(r,2.5);check(r.rivalStats().health==240,"beam");
 r.start(g,z,false,1560);check(r.rivalStats().health==1000&&r.playerStats().health==1000,"restart");advance(r,1.4);g.setMovement(false,true);advance(r,10);check(g.position()+95<=z.position(),"pushbox no crossover");
 Rem rem;
 for(auto selected:{FighterId::Gojo,FighterId::Zuko,FighterId::Rem}) for(auto opponent:{FighterId::Gojo,FighterId::Zuko,FighterId::Rem}) {
  if(selected==opponent) continue;
  r.start(g,z,rem,selected,opponent,2400); advance(r,1.4);
  check(&r.player()!=&r.rival(),"distinct fighters");
  r.simulateHealth(-150);check(r.playerStats().health==850,"health test subtract");
  r.simulateHealth(-900);check(r.playerStats().health==0&&!r.ended(),"zero hp in training");
  r.simulateHealth(2000);check(r.playerStats().health==1000,"health test clamp");
  r.simulateUltimate(false,125);check(r.playerStats().ultimateEnergy==100,"player energy cap");
  r.simulateUltimate(false,-200);check(r.playerStats().ultimateEnergy==0,"player energy floor");
  r.simulateUltimate(true,25);check(r.rivalStats().ultimateEnergy==25,"rival independent energy");
 }
 r.start(g,z,rem,FighterId::Gojo,FighterId::Rem,2400);advance(r,1.4);g.place(rem.position()-120);g.punch();advance(r,.5);check(r.rivalStats().health==930,"real hits on Rem");
 r.start(g,z,rem,FighterId::Rem,FighterId::Gojo,2400);advance(r,1.4);check(&r.player()==&rem,"Rem selection");
 double startX=rem.position(); rem.setMovement(false,true); advance(r,.8);check(rem.position()>startX,"Rem walk");rem.setMovement(true,false);advance(r,.6);check(rem.position()<startX+150,"Rem backing");rem.setMovement(false,false);rem.jump();advance(r,.4);check(rem.height()>0,"Rem jump");advance(r,1.0);check(rem.height()==0&&rem.frame()==Character::Idle,"Rem lands");
 rem.special1();rem.special2();rem.ultimate();rem.punch();rem.kick();rem.setGuard(true);rem.setCrouch(true);check(rem.state()==Character::Standing,"Rem abilities disabled");
 MeterDisplay display;display.step(.5,.75,.016);check(display.health<1&&display.health>.5&&display.ultimate>0&&display.ultimate<.75,"smooth visual interpolation");for(int i=0;i<200;++i)display.step(.5,.75,.016);check(display.health==.5&&display.ultimate==.75,"meter convergence");
 std::cout<<"Combat training passed\n";
}
