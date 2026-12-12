#include <bake.h>

#include <algorithm>
#include <utility>
#include <vector>



namespace
{
    bool fail(std::string & error, std::string const & why)
    {
        error = why;
        return false;
    }



    bool bare(dataset::Word const & word)
    {
        return word.pos.currently_set().empty() && word.flags.currently_set().empty() && word.syn.empty() &&
               word.ant.empty();
    }



    bool lists(std::vector<int> const & links, int target)
    {
        return std::find(links.begin(), links.end(), target) != links.end();
    }



    // the links of a word, synonyms or antonyms
    std::vector<int> const & links_of(dataset::Word const & word, bool synonyms)
    {
        return synonyms ? word.syn : word.ant;
    }
}



namespace dataset
{
    bool bake(
        Contributions const & parent,
        Collection const & fork,
        Contributions & baked,
        std::string & error
    )
    {
        Contributions const & corrections = fork.corrections;
        Contributions const & contributions = fork.contributions;
        int const corrected_count = static_cast<int>(corrections.words().size());
        int const contributed_count = static_cast<int>(contributions.words().size());

        // the parent's position of each correction's word, and of each contribution's word, -1 for a new
        // word
        std::vector<int> corrected(corrected_count);
        for (int i = 0; i < corrected_count; ++i)
        {
            std::string const & spelling = corrections.words()[i].spelling;
            corrected[i] = parent.position(spelling);
            if (corrected[i] < 0)
                return fail(error, "corrections, '" + spelling + "': removes nothing, since the parent has "
                                   "no '" + spelling + "'");
        }
        std::vector<int> contributed(contributed_count);
        for (int i = 0; i < contributed_count; ++i)
            contributed[i] = parent.position(contributions.words()[i].spelling);

        // what the corrections remove: whole words, and of each word its parts of speech, flags and links
        std::vector<bool> removed(parent.words().size(), false);
        std::vector<Word> taken(parent.words().size());
        for (int i = 0; i < corrected_count; ++i)
        {
            Word const & correction = corrections.words()[i];
            int const at = corrected[i];
            Word const & had = parent.words()[at];
            auto const refuse =
                [&](std::string const & what, std::string const & lacking)
                {
                    return fail(error, "corrections, '" + correction.spelling + "': removes " + what +
                                       ", which " + lacking);
                };
            std::string const lacking{"the parent's '" + correction.spelling + "' doesn't have"};
            if (bare(correction))
                removed[at] = true;
            for (auto const & part : correction.pos.currently_set())
                if (!had.pos.is_set(part))
                    return refuse("the part of speech " + part.as_string(), lacking);
            for (auto const & flag : correction.flags.currently_set())
                if (!had.flags.is_set(flag))
                    return refuse("is_" + flag.as_string(), lacking);
            taken[at].pos = correction.pos;
            taken[at].flags = correction.flags;
            for (bool const synonyms : {true, false})
            {
                for (int const target : links_of(correction, synonyms))
                {
                    int const to = corrected[target];
                    bool const linked = lists(links_of(had, synonyms), to) ||
                                        lists(links_of(parent.words()[to], synonyms), at);
                    if (!linked)
                        return refuse(std::string{"the "} + (synonyms ? "syn" : "ant") + " link to '" +
                                          corrections.words()[target].spelling + "'",
                                      "the parent has neither way");
                    (synonyms ? taken[at].syn : taken[at].ant).push_back(to);
                }
            }
        }

        // a contribution may add nothing the corrections remove
        for (int i = 0; i < contributed_count; ++i)
        {
            Word const & contribution = contributions.words()[i];
            int const at = contributed[i];
            auto const refuse =
                [&](std::string const & what)
                {
                    return fail(error, "'" + contribution.spelling + "': adds " + what +
                                       ", which its corrections remove");
                };
            if (at < 0)
                continue;
            if (removed[at])
                return refuse("the word");
            for (auto const & part : contribution.pos.currently_set())
                if (taken[at].pos.is_set(part))
                    return refuse("the part of speech " + part.as_string());
            for (auto const & flag : contribution.flags.currently_set())
                if (taken[at].flags.is_set(flag))
                    return refuse("is_" + flag.as_string());
            for (bool const synonyms : {true, false})
                for (int const target : links_of(contribution, synonyms))
                    if (contributed[target] >= 0 &&
                            lists(links_of(taken[at], synonyms), contributed[target]))
                        return refuse(std::string{"the "} + (synonyms ? "syn" : "ant") + " link to '" +
                                      contributions.words()[target].spelling + "'");
        }

        // the parent's words less the removed ones, then the new words
        Contributions read;
        std::vector<int> from_parent(parent.words().size(), -1);
        for (size_t at = 0; at < parent.words().size(); ++at)
            if (!removed[at])
                from_parent[at] = read.add(parent.words()[at].spelling);
        std::vector<int> from_contributions(contributed_count);
        for (int i = 0; i < contributed_count; ++i)
            from_contributions[i] = contributed[i] < 0 ? read.add(contributions.words()[i].spelling)
                                                       : from_parent[contributed[i]];

        for (size_t at = 0; at < parent.words().size(); ++at)
        {
            if (removed[at])
                continue;
            Word const & had = parent.words()[at];
            Word & word = read[from_parent[at]];
            word.pos = had.pos;
            for (auto const & part : taken[at].pos.currently_set())
                word.pos.unset(part);
            word.flags = had.flags;
            for (auto const & flag : taken[at].flags.currently_set())
                word.flags.unset(flag);
            for (bool const synonyms : {true, false})
                for (int const target : links_of(had, synonyms))
                    if (!removed[target] && !lists(links_of(taken[at], synonyms), target))
                        (synonyms ? word.syn : word.ant).push_back(from_parent[target]);
        }
        for (int i = 0; i < contributed_count; ++i)
        {
            Word const & contribution = contributions.words()[i];
            Word & word = read[from_contributions[i]];
            for (auto const & part : contribution.pos.currently_set())
                word.pos.set(part);
            for (auto const & flag : contribution.flags.currently_set())
                word.flags.set(flag);
            for (bool const synonyms : {true, false})
            {
                std::vector<int> targets;
                for (int const target : links_of(contribution, synonyms))
                    targets.push_back(from_contributions[target]);
                add_links(synonyms ? word.syn : word.ant, targets);
            }
        }

        baked = std::move(read);
        error.clear();
        return true;
    }
}
