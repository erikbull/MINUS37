#include "../Source/Minus37/Public/UI/HudState.h"
#include "../Source/Minus37/Public/UI/TitleState.h"
#include "../Source/Minus37/Public/UI/MenuPresentation.h"
#include <cassert>
#include <cstdio>
int main()
{
    {
        using namespace Winter;
        constexpr int Chunk = 44100 * 4;
        const int Total = 2 * Chunk + 4;
        int Position = 0;
        int Count = 0;
        while (const int Amount = MenuPcmAmount(Position, Total, Chunk))
        {
            assert(Amount > 0 && Amount <= Chunk);
            Position += Amount;
            ++Count;
        }
        assert(Position == Total && Count == 3 && MenuPcmAmount(Position, Total, Chunk) == 0);
        assert(MenuPcmAmount(0, 0, Chunk) == 0);
        assert(DistrictBlock(-4800, -4800) == 0);
        assert(DistrictBlock(-2400, -4800) == 4);
        assert(DistrictBlock(0, 0) == 10);
        assert(DistrictBlock(4799, 4799) == 15);
        assert(DistrictBlock(4800, 0) == -1 && DistrictBlock(-4801, 0) == -1);
        puts("PASS: non-looping PCM slices and procedural district boundaries");
    }
    {
        using namespace Winter;
        TitleState title;
        assert(title.Accept() == Cue::Start);
        assert(title.Move(-1) == Cue::Focus && title.Selection == 3);
        assert(title.Accept() == Cue::Open && title.Screen == Page::Exit && title.Selection == 0);
        assert(title.Accept() == Cue::Back && title.Screen == Page::Home);
        assert(title.Back() == Cue::Open && title.Screen == Page::Exit);
        title.Move(1);
        assert(title.Accept() == Cue::Quit);
        title.Back();
        title.Select(1);
        assert(title.Accept() == Cue::Open && title.Screen == Page::Dossier);
        assert(title.Move(-1) == Cue::Focus && title.Selection == 2);
        assert(title.Back() == Cue::Back && title.Selection == 1);
        title.Move(1);
        assert(title.Accept() == Cue::Open && title.Screen == Page::Settings);
        assert(title.Accept() == Cue::None && title.Back() == Cue::Back && title.Selection == 2);
        puts("PASS: title actions, focus wrap, return, exit confirmation");
    }
    {
        FWinterRules g;
        g.Collect(EItemKind::Rifle);
        assert(g.Weapons.Rifle && g.Weapons.RifleLoaded == 1 && g.Weapons.Rounds == 1);
        g.Collect(EItemKind::Rifle);
        assert(g.Weapons.RifleLoaded == 1 && g.Weapons.Rounds == 3);
        g.Collect(EItemKind::RifleRound);
        g.Collect(EItemKind::Shells);
        g.Collect(EItemKind::Magazine);
        assert(g.Weapons.Rounds == 4 && g.Weapons.Ammo == 32 && g.Weapons.Mags == 3);
        g.Collect(EItemKind::Food);
        g.Collect(EItemKind::Wood);
        g.Collect(EItemKind::Lighter);
        g.Collect(EItemKind::Cigarettes);
        assert(g.Food == 3 && g.Wood == 6 && g.Lighters == 2 && g.Cigs == 5);
        g.Collect(EItemKind::Kit);
        g.Collect(EItemKind::Serum);
        g.Collect(EItemKind::Vaccine);
        assert(g.Craft() && g.Med == 3);
        g.Eat();
        g.Vaccinate();
        assert(g.Med == 3 && g.Food == 3);
        g.Full = 40;
        g.Hp = 90;
        g.Virus = 50;
        g.Eat();
        g.Vaccinate();
        assert(g.Med == 2 && g.Hp == 100 && g.Full == 85 && g.Virus == 0 && g.Food == 2);
        g.Bag = true;
        assert(!g.Switch(2) && g.Fire() == -1 && !g.StartReload());
        g.Bag = false;
        assert(g.Fire() == 0);
        g.Hp = 0;
        assert(!g.StartReload() && g.Fire() == -1);
        puts("PASS: supplies, duplicate rifle, consumables, inventory and health guards");
    }

    {
        FWinterRules g;
        using Winter::HudState;
        assert(!HudState(g).Chill && !HudState(g).Injury && HudState(g).Health == 1);
        g.Hp = 25;
        g.Heat = 30;
        assert(HudState(g).Injury > 0 && HudState(g).Chill > 0 && HudState(g).Health == .25f);
        g.Hp = -2;
        g.Heat = 90;
        g.Frostbite = 35;
        assert(HudState(g).Health == 0 && HudState(g).Chill > 0 && HudState(g).Freeze > 0);
        g.Frostbite = 0;
        float previous = 0;
        for (int level = 100; level >= 0; --level)
        {
            g.Hp = g.Heat = float(level);
            const HudState s(g);
            assert(s.Freeze >= previous && s.Freeze <= 1 && s.Injury >= 0 && s.Injury <= 1);
            if (level >= 45)
                assert(s.Injury == 0);
            if (level >= 35)
                assert(s.Freeze == 0);
            previous = s.Freeze;
        }
        Winter::HudExposure slow, fast;
        const HudState danger(g);
        assert(danger.Injury == 1 && danger.Freeze == 1);
        for (int i = 0; i < 30; i++)
            slow.Update(danger, 1.f / 30);
        for (int i = 0; i < 120; i++)
            fast.Update(danger, 1.f / 120);
        assert(std::abs(slow.Ice - fast.Ice) < .0001f && std::abs(slow.Red - fast.Red) < .0001f);
        assert(slow.Ice > 0 && slow.Ice < 1 && slow.Red > 0 && slow.Red < 1);
        for (int i = 0; i < 30; i++)
            slow.Update(danger, 1.f / 30);
        assert(slow.IceWave > .999f);
        for (int i = 0; i < 90; i++)
            slow.Update(danger, 1.f / 30);
        assert(std::abs(slow.RedWave) < .0001f);
        for (int i = 0; i < 90; i++)
            slow.Update(danger, 1.f / 30);
        assert(std::abs(slow.IceWave) < .0001f);
        g.Hp = g.Heat = 100;
        const HudState safe(g);
        slow.Update(safe, .05f);
        assert(slow.Ice > .9f && slow.Red > .9f);
        for (int i = 0; i < 300; i++)
            slow.Update(safe, 1.f / 30);
        assert(slow.Ice < .001f && slow.Red < .001f);
        puts("PASS: smooth recovery, mixed exposure, 5s/8s waves and 30/120 fps");
        g.Weapons.Barrel[0] = 2;
        const HudState shotgun(g);
        assert(shotgun.Capacity == 2 && !shotgun.Loaded[0] && shotgun.Loaded[1]);
        g.Weapons.Pistol = true;
        g.Weapons.Magazine = 3;
        const HudState pistol(g);
        assert(pistol.Capacity == 8 && pistol.Reserve == g.Weapons.Mags);
        for (int i = 0; i < 8; i++)
            assert(pistol.Loaded[i] == (i < 3));
        g.Weapons.Pistol = false;
        g.Weapons.ScopedGun = true;
        assert(HudState(g).Capacity == 1 && !HudState(g).Loaded[0]);
        g.Weapons.RifleLoaded = 1;
        assert(HudState(g).Loaded[0]);
        puts("PASS: HUD thresholds, frostbite, barrels, magazine and rifle");
    }
    FWinterRules cold;
    cold.MeleeHit(true);
    assert(cold.Hp == 88 && cold.Frostbite == 35 && cold.Heat == 82 && cold.Virus == 0 &&
           cold.Speed(false, false) < 450);
    cold.Step(1, false);
    assert(cold.Frostbite > 34 && cold.Frostbite < 35);
    for (int i = 0; i < 3; i++)
        cold.MeleeHit(true);
    assert(cold.Frostbite == 100 && cold.Speed(false, false) == 225);
    cold.Step(8, true);
    assert(!cold.Frostbite && cold.Speed(false, false) == 450);
    cold.MeleeHit(false);
    assert(cold.Virus == 12 && !cold.Frostbite);
    puts("PASS: frostbite, slowing, fire recovery and normal bite");
    FWinterRules r;
    assert(!r.StartReload() && r.Fire() == 0 && r.Fire() == -1);
    assert(r.StartReload() && r.Weapons.Open && r.Weapons.Barrel[0] == 0 && r.Weapons.Barrel[1] == 1);
    assert(!r.StartReload() && !r.Switch(3) && r.Fire() == -1);
    r.Step(2, true);
    assert(r.Weapons.Ready(0) && r.Weapons.Ready(1) && r.Weapons.Ammo == 23);
    assert(r.Fire() == 1);
    r.Step(.4f, true);
    assert(r.Fire() == 0 && r.StartReload());
    for (int i = 0; i < 200; i++)
        r.Step(.01f, true);
    assert(r.Weapons.Ammo == 21 && r.Weapons.Ready(0) && r.Weapons.Ready(1));
    r.Weapons.Ammo = 1;
    r.Fire();
    r.Step(.4f, true);
    r.Fire();
    assert(r.StartReload());
    r.Step(2, true);
    assert(r.Weapons.Ready(0) && !r.Weapons.Ready(1) && !r.Weapons.Ammo && !r.StartReload());
    r.Cigs = 4;
    assert(r.Smoke() && !r.Smoke());
    r.Step(60, true);
    assert(!r.Addicted && r.Urge == 0);
    for (int i = 0; i < 3; i++)
    {
        assert(r.Smoke());
        r.Step(12, true);
    }
    r.Step(167, true);
    assert(r.Addicted && !r.Urge);
    r.Step(1, true);
    assert(r.Urge > 0 && !r.Withdrawal);
    r.Step(1260, true);
    assert(r.Withdrawal);
    r.Step(20 * 1440 - 1, true);
    assert(r.Withdrawal);
    r.Step(1, true);
    assert(!r.Addicted && !r.Withdrawal && !r.Urge);
    FWinterRules g;
    assert(g.Switch(3) && !g.StartReload());
    for (int i = 0; i < 8; i++)
    {
        assert(g.Fire() == 3);
        g.Step(.3f, true);
    }
    assert(g.Fire() == -1 && g.StartReload() && !g.Switch(1));
    g.Step(1.3f, true);
    assert(g.Weapons.Magazine == 8 && g.Weapons.Mags == 1 && g.Weapons.Ammo == 24 && g.Switch(1));
    puts("PASS: one-key shotgun, magazine, craving 3h/24h/21d");
    FWinterRules s;
    s.Virus = 12;
    s.Step(10, false);
    assert(s.Heat < 100 && s.Full < 100 && s.Virus > 12);
    s.Step(10, true);
    assert(s.Heat == 100);
    int guns = 0;
    for (int i = 0; i < 1000; i++)
        guns += Winter::RifleCache(i);
    assert(guns == 15);
    assert(Winter::StepNoise(true, true) == 250 && s.Speed(true, true) == 220);
    assert(s.Speed(false, false) == 450 && s.Speed(false, true) == 700);
    assert(!s.Switch(2) && !s.Craft());
    s.Kit = s.Serum = 1;
    assert(s.Craft() && !s.Craft());
    s.Weapons.Rifle = true;
    s.Weapons.Rounds = 1;
    assert(s.Switch(2) && s.Fire() == -1 && s.StartReload());
    assert(!s.StartReload() && s.Fire() == -1);
    s.Step(1.2f, true);
    assert(s.Weapons.RifleLoaded == 1 && !s.Weapons.Rounds && !s.StartReload() && s.Fire() == 2);
    s.Step(2, true);
    assert(s.Fire() == -1 && s.Switch(1) && s.Weapons.Ammo == 24 && s.Weapons.Ready(0));
    puts("PASS: rifle cache, speed, crouch, craft, rifle");
    puts("PASS: fire, cooldown, reload, ejection, cocking, habit, hunger, cold, infection");
}
