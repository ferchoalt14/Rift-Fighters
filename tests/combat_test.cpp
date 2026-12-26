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
 start(true);check(&r.player()==&z&&&r.rival()==&g,"reverse selection");z.place(g.position()-380);z.special1();advance(r,1.0);check(r.rivalStats().health==885,"fireball direct damage");
 start(true);z.place(g.position()-135);z.special2();advance(r,.7);check(r.rivalStats().health==905&&r.rivalEffects().active(StatusEffect::Burn),"wall direct hit and guaranteed burn");advance(r,5.1);check(r.rivalStats().health==855&&!r.rivalEffects().active(StatusEffect::Burn),"wall once plus five burn ticks");
 start(true);z.place(g.position()-380);z.ultimate();advance(r,1.6);check(r.rivalStats().health==450&&r.rivalEffects().active(StatusEffect::Burn),"beam direct hit and guaranteed burn");advance(r,5.1);check(r.rivalStats().health==400,"beam burn total");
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
 rem.place(g.position()-150);rem.punch();advance(r,.8);check(r.rivalStats().health==920,"Rem normal");rem.kick();advance(r,1);check(r.rivalStats().health==805,"Rem heavy");
 r.start(g,z,rem,FighterId::Rem,FighterId::Gojo,2400);advance(r,1.4);rem.place(g.position()-650);rem.special1();advance(r,1.8);check(r.rivalStats().health==865,"Al Huma long range");check(remRules.special1.status==StatusEffect::Freeze&&remRules.special1.statusProbability==1.0&&r.rivalEffects().active(StatusEffect::Freeze),"Freeze applied");
 r.start(g,z,rem,FighterId::Rem,FighterId::Gojo,2400);advance(r,1.4);rem.place(g.position()-490);rem.special2();advance(r,1.2);check(r.rivalStats().health==910,"chain hits once");check(std::abs(g.position()-rem.position()-Rem::chainGap)<1,"chain pulls to gap");
 r.start(g,z,rem,FighterId::Rem,FighterId::Gojo,2400);advance(r,1.4);rem.place(g.position()-600);rem.special2();advance(r,1.2);check(r.rivalStats().health==1000,"chain misses beyond range");
 rem.ultimate();advance(r,1.2);check(rem.oni(),"Oni activates");double before=rem.position();rem.setMovement(false,true);advance(r,.5);check(std::abs(rem.position()-before-126)<1,"Oni movement boost");rem.setMovement(false,false);rem.place(g.position()-150);rem.punch();advance(r,.8);check(r.rivalStats().health==900,"Oni damage boost");advance(r,8);check(!rem.oni(),"Oni expires");rem.ultimate();advance(r,1.2);check(rem.oni(),"Oni can reactivate");r.start(g,z,rem,FighterId::Rem,FighterId::Gojo,2400);check(!rem.oni(),"Oni reset");
 // Independent status engine: refresh without stacking, preserve tick cadence.
 StatusEffects effects; effects.apply(StatusEffect::Burn,5);check(effects.step(.5)==0,"burn waits one second");effects.apply(StatusEffect::Burn,5);check(effects.step(.5)==10,"refresh preserves tick");check(effects.step(4.5)==40&&!effects.active(StatusEffect::Burn),"burn no stacking and expires");
 effects.apply(StatusEffect::Freeze,5);check(std::abs(effects.movementFactor()-.65)<1e-9,"freeze movement factor");effects.step(5);check(effects.movementFactor()==1,"freeze expiry");
 start();r.simulateStatus(StatusEffect::Burn);r.simulateStatus(StatusEffect::Freeze);g.setMovement(true,false);double x0=g.position();advance(r,1);check(std::abs(g.position()-x0+175*.65)<.01,"self freeze slows horizontal movement");check(r.playerStats().health==990&&r.playerEffects().active(StatusEffect::Freeze),"self burn ticks");g.setMovement(false,false);g.jump();advance(r,.4);check(g.height()>0,"freeze permits jumping");advance(r,3.7);check(!r.playerEffects().active(StatusEffect::Freeze)&&r.playerStats().health==950,"self statuses expire");
 start(true);z.special2();advance(r,.7);double wall=z.firewall().x;g.setMovement(true,false);advance(r,1.8);check(g.position()>=wall+FireWall::collisionRadius-1e-8,"rival cannot cross wall");check(r.rivalEffects().active(StatusEffect::Burn)&&r.rivalStats().health<=905,"rival contact damage and burn");z.setMovement(false,true);advance(r,.3);check(z.position()<=wall-FireWall::collisionRadius+1e-8,"caster blocked without burn");check(!r.playerEffects().active(StatusEffect::Burn),"caster immune to own wall");advance(r,2);check(!z.firewall().active&&g.position()<wall+FireWall::collisionRadius,"wall expires and opens path");
 r.start(g,z,rem,FighterId::Rem,FighterId::Gojo,2400);check(rem.frame()==Character::Intro1,"rem intro1");advance(r,.4);check(rem.frame()==Character::Intro2,"rem intro2");advance(r,.4);check(rem.frame()==Character::Intro3,"rem intro3");advance(r,.6);rem.setGuard(true);check(rem.frame()==Character::Guard1,"rem guard enter");advance(r,.15);check(rem.frame()==Character::Guard2,"rem guard held");rem.setGuard(false);advance(r,.15);rem.testResult(true);check(rem.frame()==Character::Win1,"rem win1");advance(r,.6);check(rem.frame()==Character::Win2,"rem win2");advance(r,.5);check(rem.frame()==Character::Win3,"rem win3");
 check(zukoRules.heavy.statusProbability==.65&&zukoRules.special1.statusProbability==.8&&zukoRules.special2.statusProbability==1&&zukoRules.ultimate.statusProbability==1,"configured burn probabilities");
 MeterDisplay display;display.step(.5,.75,.016);check(display.health<1&&display.health>.5&&display.ultimate>0&&display.ultimate<.75,"smooth visual interpolation");for(int i=0;i<200;++i)display.step(.5,.75,.016);check(display.health==.5&&display.ultimate==.75,"meter convergence");
 std::cout<<"Combat training passed\n";
}
