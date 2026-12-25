#include "MatchmakerTabAgent.h"

#include "IndicatorWindow.h"
#include "TabDescriptionWindow.h"
#include "AboutWindow.h"
#include "AccessHelpWindow.h"
#include "BasesWindow.h"
#include "MatchmakerHelpWindow.h"
#include "MatchmakerTab.h"


MatchmakerTabAgent::MatchmakerTabAgent(
    std::shared_ptr<TabDescriptionWindow> pdw,
    std::shared_ptr<IndicatorWindow> iw
)
    : tab_desc_win{pdw}
    , indicator_win{iw}
    , access_help_win{std::make_shared<AccessHelpWindow>()}
    , help_win{std::make_shared<MatchmakerHelpWindow>()}
    , about_win{std::make_shared<AboutWindow>()}
    , bases_win{std::make_shared<BasesWindow>(*about_win)}
    , matchmaker_tab{std::make_shared<MatchmakerTab>()}
{
    matchmaker_tab->add_window(tab_desc_win.get());
    matchmaker_tab->add_window(indicator_win.get());
    matchmaker_tab->add_window(access_help_win.get());
    matchmaker_tab->add_window(bases_win.get());
    matchmaker_tab->add_window(about_win.get());
    matchmaker_tab->add_window(help_win.get());
    matchmaker_tab->set_active_window(bases_win.get());

    bases_win->set_left_neighbor(Tab::matchmaker::grab(), about_win.get());
    bases_win->set_right_neighbor(Tab::matchmaker::grab(), about_win.get());
    about_win->set_left_neighbor(Tab::matchmaker::grab(), bases_win.get());
    about_win->set_right_neighbor(Tab::matchmaker::grab(), bases_win.get());
}
