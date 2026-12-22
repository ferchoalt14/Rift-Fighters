#include "../zuko.h"
#include "../stage.h"
#include <cassert>
#include <array>
#include <cmath>
#include <iostream>
#include <cstdlib>
#include <type_traits>
void check(bool ok,const char *msg) { if(!ok) { std::cerr<<msg<<'\n'; std::exit(1); } }
void step(Character &c,int count) { for(int i=0;i<count;++i)c.step(0.01); }
int main() {
    static_assert(std::is_base_of_v<Character,Zuko>);
    Zuko z; Character &c=z;
    c.punch(); std::array<bool,6> punch{};
    constexpr Character::Frame p[]{Character::Punch1,Character::Punch2,Character::Punch3,Character::Punch4,Character::Punch5,Character::Punch6};
    for(int t=0;t<70;++t){for(int i=0;i<6;++i)if(c.frame()==p[i])punch[i]=true;step(c,1);}
    for(bool v:punch)check(v,"all six punch frames"); check(c.state()==Character::Standing,"punch ends");
    c.kick(); std::array<bool,7> kick{};
    constexpr Character::Frame k[]{Character::Kick1,Character::Kick2,Character::Kick3,Character::Kick4,Character::Kick5,Character::Kick6,Character::Kick7};
    for(int t=0;t<88;++t){for(int i=0;i<7;++i)if(c.frame()==k[i])kick[i]=true;step(c,1);}
    for(bool v:kick)check(v,"all seven kick frames"); check(c.state()==Character::Standing,"kick ends");
    c.special1(); check(c.frame()==Character::Special1Frame1,"fireball starts"); step(c,15);check(c.frame()==Character::Special1Frame2,"second frame"); step(c,17);check(c.frame()==Character::Special1Frame3 && z.fireball().phase==ProjectilePhase::Flying,"launch after animation");
    double ballX=z.fireball().x;step(c,25);check(c.state()==Character::Standing && z.fireball().x>ballX,"independent projectile");
    c.special1();check(c.state()==Character::Standing,"no duplicate active projectile");step(c,60);check(z.fireball().phase==ProjectilePhase::Impact,"fire impact");step(c,50);check(z.fireball().phase==ProjectilePhase::Inactive,"fire expires");
    c.special2();check(c.frame()==Character::Special2Frame1,"wall starts");step(c,17);check(c.frame()==Character::Special2Frame2,"wall second");step(c,16);check(c.frame()==Character::Special2Frame3 && z.firewall().active,"wall rises");step(c,25);check(c.state()==Character::Standing,"wall casting ends"); double wallX=z.firewall().x;
    c.special2();check(c.state()==Character::Standing,"only one wall active");c.setMovement(false,true);step(c,100);check(c.position()>Character::startX && z.firewall().x==wallX,"wall stays fixed");c.setMovement(false,false);step(c,199);check(z.firewall().active,"full three second hold");step(c,50);check(!z.firewall().active,"wall fades and expires");
    c.ultimate();check(c.state()==Character::CastingUltimate,"ultimate starts");
    std::array<bool,7> ult{}; double prev=0; bool impact=false;
    for(int t=0;t<260;++t){auto f=c.frame();if(f>=Character::Ultimate1&&f<=Character::Ultimate7)ult[f-Character::Ultimate1]=true; const auto &b=z.dragonBeam(); if(b.active){check(b.length()>=prev-1e-6,"beam grows");prev=b.length();check(b.end<=c.arenaWidth(),"beam bounded");impact|=b.impacting();}step(c,1);}
    for(bool seen:ult)check(seen,"all seven ultimate frames");check(impact && !z.dragonBeam().active && c.state()==Character::Standing,"ultimate impact and recovery");
    c.beginRound();check(c.frame()==Character::Intro1,"intro first pose");step(c,70);check(c.frame()==Character::Intro2,"intro second pose");step(c,60);check(c.state()==Character::Standing,"intro ends");
    c.testHit(false);check(c.frame()==Character::Hitted1,"hit first");step(c,15);check(c.frame()==Character::Hitted2,"hit second");step(c,20);check(c.state()==Character::Standing,"hit ends");
    c.testHit(true);check(c.frame()==Character::HardHit,"hard hit");bool air=false,ground=false,recover=false;for(int i=0;i<250;++i){air|=c.frame()==Character::Air1||c.frame()==Character::Air2;ground|=c.frame()==Character::Ground2;recover|=c.frame()==Character::GetUp3;step(c,1);}check(air&&ground&&recover&&c.state()==Character::Standing,"knockback and recovery");
    c.testResult(true);check(c.frame()==Character::Win1,"win start");step(c,105);check(c.frame()==Character::Win3,"win final");step(c,160);check(c.state()==Character::Standing,"win returns idle");
    c.testResult(false);check(c.frame()==Character::Lose1,"lose start");step(c,145);check(c.frame()==Character::Lose4,"lose final");step(c,120);check(c.state()==Character::Standing,"lose returns idle");
    for(const auto &stage:stages){c.setArenaWidth(stage.worldWidth(540));c.reset();c.setMovement(false,true);step(c,2000);check(c.position()==c.rightLimit(),"right map boundary");c.setMovement(false,false);c.special1();step(c,40);check(z.fireball().x<=c.arenaWidth()-35,"projectile bounded");c.reset();check(!z.firewall().active&&z.fireball().phase==ProjectilePhase::Inactive,"reset effects");c.setMovement(true,false);step(c,2000);check(c.position()==Character::minX,"left map boundary");c.reset();c.jump();step(c,120);check(c.height()==0 && c.state()==Character::Standing,"jump landing");}
    std::cout<<"Zuko: animation sequences, fireball, wall lifetime, movement and 13 stages passed\n";
}
