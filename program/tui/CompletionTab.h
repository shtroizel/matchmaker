#pragma once

#include <string>
#include <stack>
#include <vector>

#include "AbstractTab.h"



// create Tab variant, "completion" as a handle to CompletionTab
GROW_MATCHABLE(Tab, completion)

/**
 * CompletionTab manages windows used for the application's core functionality
 */
class CompletionTab : public AbstractTab
{
public:
    CompletionTab();

private:
    // resolved dependencies
    int indicator_position() const final { return 0; }
    Tab::Type as_matchable() const final { return Tab::completion::grab(); }
};
