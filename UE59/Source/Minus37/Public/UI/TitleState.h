#pragma once
#include <algorithm>
namespace Winter
{
enum class Page
{
    Home,
    Dossier,
    Settings,
    Exit
};
enum class Cue
{
    None,
    Focus,
    Open,
    Back,
    Start,
    Quit
};
struct TitleState
{
    Page Screen = Page::Home;
    int Selection = 0;
    bool CoopEnabled = false, CanResume = false;
    int ExtraRows() const { return CoopEnabled ? 1 + int(CanResume) : 0; }
    int Count() const
    {
        switch (Screen)
        {
        case Page::Home: return 4 + ExtraRows();
        case Page::Dossier:
            return 3;
        case Page::Exit:
            return 2;
        default:
            return 4;
        }
    }
    Cue Select(int Row)
    {
        if (Row < 0 || Row >= Count() || Row == Selection)
            return Cue::None;
        Selection = Row;
        return Cue::Focus;
    }
    Cue Move(int Direction) { return Select((Selection + Direction + Count()) % Count()); }
    Cue Back()
    {
        if (Screen == Page::Home)
        {
            Screen = Page::Exit;
            Selection = 0;
            return Cue::Open;
        }
        Selection = ExtraRows() + (Screen == Page::Dossier ? 1 : Screen == Page::Settings ? 2 : 3);
        Screen = Page::Home;
        return Cue::Back;
    }
    Cue Accept()
    {
        if (Screen == Page::Exit)
            return Selection == 1 ? Cue::Quit : Back();
        if (Screen == Page::Dossier)
            return Move(1);
        if (Screen == Page::Settings)
            return Cue::None;
        const int Action = Selection - ExtraRows();
        if (Action <= 0)
            return Cue::Start;
        Screen = Action == 1 ? Page::Dossier : Action == 2 ? Page::Settings : Page::Exit;
        Selection = 0;
        return Cue::Open;
    }
};
} // namespace Winter
