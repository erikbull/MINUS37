#include "../Source/Minus37/Rules.h"
#include <cassert>
#include <cstdio>
int main(){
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
 int balls=0,guns=0;
 for(int i=0;i<1000;i++){
  balls+=Winter::SpawnBall(i);guns+=s.Kill(Sniper,i);
  for(int kind:{Walker,Snowman,Snowball})assert(!s.Kill(kind,i));
 }
 assert(balls==8&&guns==15&&!s.WhiteDeath);
 assert(!s.Kill(Giant,0)&&s.WhiteDeath);
 assert(Winter::Diameter(0)==55&&Winter::Diameter(45)==200&&Winter::Diameter(100)==200);
 assert(Winter::StepNoise(true,true)==250&&s.Speed(true,true)==220);
 s.Freeze();assert(s.Frost==35&&s.Heat==82&&s.Speed(false,false)<450);
 s.Step(1,false);assert(s.Frost>34);s.Step(3,true);assert(!s.Frost);
 assert(!s.Switch(2)&&!s.Craft());s.Kit=s.Serum=1;assert(s.Craft()&&!s.Craft());
 s.Rifle=true;s.Rounds=1;assert(s.Switch(2)&&s.Fire()==-1&&s.StartReload());
 assert(!s.StartReload()&&s.Fire()==-1);s.Step(1.2f,true);
 assert(s.RifleLoaded==1&&!s.Rounds&&!s.StartReload()&&s.Fire()==2);s.Step(2,true);
 assert(s.Fire()==-1&&s.Switch(1)&&s.Ammo==24&&s.Ready(0));
 puts("PASS: rare rolls, rewards, frost, crouch, craft, rifle");
 puts("PASS: fire, cooldown, reload, ejection, cocking, habit, hunger, cold, infection");
}
