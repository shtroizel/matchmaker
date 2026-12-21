#pragma once

#include <memory>
#include <stack>

#include "CompletionTab.h"
#include "word_stack_element.h"



class AntonymWindow;
class AttributeWindow;
class CompletionStack;
class CompletionWindow;
class FilterWindow;
class CompletionHelpWindow;
class IndicatorWindow;
class InputWindow;
class LengthCompletionWindow;
class OrdinalSummationWindow;
class TabDescriptionWindow;
class SynonymWindow;


/**
 * CompletionTabAgent constructs and provides access to CompletionTab
 */
class CompletionTabAgent
{
public:
    CompletionTabAgent(CompletionTabAgent const &) = delete;
    CompletionTabAgent & operator=(CompletionTabAgent const &) = delete;

    CompletionTabAgent(std::shared_ptr<TabDescriptionWindow>, std::shared_ptr<IndicatorWindow>);
    CompletionTab * operator()() { return completion_tab.get(); }

private:
    std::shared_ptr<TabDescriptionWindow> tab_desc_win;
    std::shared_ptr<IndicatorWindow> indicator_win;

    std::shared_ptr<CompletionStack> cs;
    std::stack<word_stack_element> ws;
    std::shared_ptr<InputWindow> input_win;
    std::shared_ptr<CompletionWindow> completion_win;
    std::shared_ptr<LengthCompletionWindow> len_completion_win;
    std::shared_ptr<OrdinalSummationWindow> ord_sum_win;
    std::shared_ptr<SynonymWindow> syn_win;
    std::shared_ptr<AntonymWindow> ant_win;
    std::shared_ptr<AttributeWindow> att_win;
    std::shared_ptr<FilterWindow> filter_win;
    std::shared_ptr<CompletionHelpWindow> completion_help_win;
    std::shared_ptr<CompletionTab> completion_tab;
};
