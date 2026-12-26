#include "../combatround.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
void ck(bool x,const char *s){if(!x){std::cerr<<s<<'\n';std::exit(1);}}
void step(CombatRound &r,double sec){for(int i=0;i<int(sec*100+.5);i++)r.step(.01);}
int main(){
 GojoAnimation g; Zuko z; Rem m; Ellie e; CombatRound r;
 auto start=[&]{r.start(g,z,m,e,FighterId::Ellie,FighterId::Gojo,2400);step(r,1.5);};
 for(auto p:{FighterId::Gojo,FighterId::Zuko,FighterId::Rem,FighterId::Ellie})for(auto o:{FighterId::Gojo,FighterId::Zuko,FighterId::Rem,FighterId::Ellie})if(p!=o){r.start(g,z,m,e,p,o,2400);step(r,1.5);ck(&r.player()!=&r.rival()&&!r.introducing(),"selection combinations");}
 start();e.punch();step(r,1.5);ck(r.rivalStats().health==935,"left click arrow hits once at range");
 start();e.special2();step(r,1.6);ck(r.rivalStats().health==855,"explosive arrow hits once");
 start();e.place(g.position()-145);double x0=g.position();e.kick();step(r,.7);ck(r.rivalStats().health==885&&g.position()>x0+20,"right click heavy and knockback");
 start();e.place(g.position()-150);e.special1();step(r,1.15);ck(r.rivalStats().health==880&&r.rivalEffects().active(StatusEffect::Burn)&&e.fireRemaining()==0,"direct bottle burn only, no ground fire");step(r,5.1);ck(r.rivalStats().health==830,"burn damage over time");
 start();g.place(e.position()+650);e.special1();step(r,1.5);ck(e.fireRemaining()>0&&r.rivalStats().health==1000,"miss creates ground fire");g.place(e.fireX());step(r,.1);ck(r.rivalStats().health==965&&r.rivalEffects().active(StatusEffect::Burn),"ground fire contact");step(r,.4);ck(r.rivalStats().health==965,"no repeated ground hit");step(r,3.0);ck(e.fireRemaining()==0,"ground fire expires");
 start();g.place(2200);e.ultimate();step(r,.7);ck(e.smokeHidden(),"smoke phase");step(r,.3);ck(e.position()>g.position()&&e.facingLeft()&&!g.facingLeft(),"warp at corner");step(r,1);ck(r.rivalStats().health==620&&r.hitCount()==2,"ultimate two hits");e.punch();step(r,1.5);ck(r.rivalStats().health==555,"arrow works after side swap");e.ultimate();step(r,2);ck(e.position()<g.position()&&!e.facingLeft(),"second warp swaps back");
 start();e.place(g.position()-96);x0=g.position();e.setMovement(false,true);step(r,.5);ck(g.position()>x0+80&&std::abs(g.position()-e.position()-96)<.001,"walking pushes dummy");e.setMovement(false,false);x0=e.position();g.setMovement(true,false);step(r,.5);ck(e.position()<x0-80&&std::abs(g.position()-e.position()-96)<.001,"dummy pushes player");
 std::cout<<"Ellie and pushback passed\n";
}
