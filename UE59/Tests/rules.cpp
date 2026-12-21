#include "../Source/Minus37/Rules.h"
#include "../Source/Minus37/FrostlineState.h"
#include <cassert>
#include <cstdio>
int main(){
 FWinterRules hudGame;
 FFrostlineState ui;
 auto show=[&](float t,bool check=false,bool pin=true){
  hudGame.Time=t;ui.Advance(hudGame,check,pin);
 };
 show(1);show(2);
 assert(!ui.HPAlpha&&!ui.ColdAlpha&&!ui.AmmoAlpha);
 hudGame.Heat=35;hudGame.Hp=79;hudGame.Fire();show(2.2f);
 assert(ui.Cold&&ui.HPAlpha==1&&ui.AmmoAlpha==1&&ui.Left==2&&ui.Right==1);
 hudGame.Heat=44;show(3);assert(ui.Cold);
 hudGame.Heat=45;show(3.1f);assert(!ui.Cold&&ui.ColdAlpha>0);
 show(4.21f);show(4.6f);assert(!ui.ColdAlpha&&!ui.AmmoAlpha&&ui.HPAlpha);
 show(5.6f);assert(!ui.HPAlpha);
 hudGame.Hp=24;show(6);show(12);assert(ui.HPAlpha==1);
 show(13,false,false);assert(!ui.HPAlpha);
 show(14,true);assert(ui.AmmoAlpha==1);
 hudGame.Pistol=true;show(15,true);assert(!ui.AmmoAlpha);
 puts("PASS: Frostline cold hysteresis, HP, fade, chamber states, timeout, pistol");
 FWinterRules cold;
 cold.MeleeHit(true);
 assert(cold.Hp==88&&cold.Frostbite==35&&cold.Heat==82&&cold.Virus==0&&cold.Speed(false,false)<450);
 cold.Step(1,false);assert(cold.Frostbite>34&&cold.Frostbite<35);
 for(int i=0;i<3;i++)cold.MeleeHit(true);
 assert(cold.Frostbite==100&&cold.Speed(false,false)==225);
 cold.Step(8,true);assert(!cold.Frostbite&&cold.Speed(false,false)==450);
 cold.MeleeHit(false);assert(cold.Virus==12&&!cold.Frostbite);
 puts("PASS: frostbite, slowing, fire recovery and normal bite");
 FWinterRules r;
 assert(!r.StartReload()&&r.Fire()==0&&r.Fire()==-1);
 assert(r.StartReload()&&r.Open&&r.Barrel[0]==0&&r.Barrel[1]==1);
 assert(!r.StartReload()&&!r.Switch(3)&&r.Fire()==-1);
 r.Step(2,true);assert(r.Ready(0)&&r.Ready(1)&&r.Ammo==23);
 assert(r.Fire()==1);r.Step(.4,true);assert(r.Fire()==0&&r.StartReload());
 for(int i=0;i<200;i++)r.Step(.01f,true);
 assert(r.Ammo==21&&r.Ready(0)&&r.Ready(1));
 r.Ammo=1;r.Fire();r.Step(.4,true);r.Fire();assert(r.StartReload());r.Step(2,true);
 assert(r.Ready(0)&&!r.Ready(1)&&!r.Ammo&&!r.StartReload());
 r.Cigs=4;assert(r.Smoke()&&!r.Smoke());
 r.Step(60,true);assert(!r.Addicted&&r.Urge==0);
 for(int i=0;i<3;i++){assert(r.Smoke());r.Step(12,true);}
 r.Step(167,true);assert(r.Addicted&&!r.Urge);
 r.Step(1,true);assert(r.Urge>0&&!r.Withdrawal);
 r.Step(1260,true);assert(r.Withdrawal);
 r.Step(20*1440-1,true);assert(r.Withdrawal);
 r.Step(1,true);assert(!r.Addicted&&!r.Withdrawal&&!r.Urge);
 FWinterRules g;assert(g.Switch(3)&&!g.StartReload());
 for(int i=0;i<8;i++){assert(g.Fire()==3);g.Step(.3f,true);}
 assert(g.Fire()==-1&&g.StartReload()&&!g.Switch(1));g.Step(1.3f,true);
 assert(g.Magazine==8&&g.Mags==1&&g.Ammo==24&&g.Switch(1));
 puts("PASS: one-key shotgun, magazine, craving 3h/24h/21d");
 FWinterRules s;s.Virus=12;s.Step(10,false);assert(s.Heat<100&&s.Full<100&&s.Virus>12);
 s.Step(10,true);assert(s.Heat==100);
 int guns=0;
 for(int i=0;i<1000;i++)guns+=Winter::RifleCache(i);
 assert(guns==15);
 assert(Winter::StepNoise(true,true)==250&&s.Speed(true,true)==220);
 assert(s.Speed(false,false)==450&&s.Speed(false,true)==700);
 assert(!s.Switch(2)&&!s.Craft());s.Kit=s.Serum=1;assert(s.Craft()&&!s.Craft());
 s.Rifle=true;s.Rounds=1;assert(s.Switch(2)&&s.Fire()==-1&&s.StartReload());
 assert(!s.StartReload()&&s.Fire()==-1);s.Step(1.2f,true);
 assert(s.RifleLoaded==1&&!s.Rounds&&!s.StartReload()&&s.Fire()==2);s.Step(2,true);
 assert(s.Fire()==-1&&s.Switch(1)&&s.Ammo==24&&s.Ready(0));
 puts("PASS: rifle cache, speed, crouch, craft, rifle");
 puts("PASS: fire, cooldown, reload, ejection, cocking, habit, hunger, cold, infection");
}
