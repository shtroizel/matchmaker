#pragma once

#include <string>

#include <dataset.h>



namespace dataset
{
    // A fork's data: the parent's words in the parent's order less the words its corrections remove, then
    // the words its contributions add; each word's parts of speech, flags and links the parent's less what
    // the corrections remove, then what the contributions add. False with the reason, and baked as it was,
    // for a correction that removes nothing from the parent and for a value the fork both adds and removes
    bool bake(
        Contributions const & parent,
        Collection const & fork,
        Contributions & baked,
        std::string & error
    );
}
