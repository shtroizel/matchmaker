#include "CompletionTab.h"

#include "AbstractWindow.h"



CompletionTab::CompletionTab() : AbstractTab()
{
    Tab::completion::grab().set_AbstractTab(this);
}
