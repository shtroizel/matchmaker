#include "test.h"

#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <regex>
#include <sstream>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

#include "files.h"
#include "json.h"
#include "matchable/matchable.h"
#include "root.h"



// how a test ended, each with the word a run says for it
PROPERTYx1_MATCHABLE(std::string, said, Verdict, passed, failed, not_run)
MATCHABLE_VARIANT_PROPERTY_VALUE(Verdict, passed, said, "passed")
MATCHABLE_VARIANT_PROPERTY_VALUE(Verdict, failed, said, "failed")
MATCHABLE_VARIANT_PROPERTY_VALUE(Verdict, not_run, said, "not run")



namespace
{
    namespace fs = std::filesystem;
    using Command = std::vector<std::string>;


    struct Test
    {
        std::string name;
        std::vector<std::string> labels;
    };


    struct Result
    {
        std::string name;
        Verdict::Type verdict;
        // why a test that failed never started, when ctest says so
        std::string why;
    };


    // starts a program in a folder and hands each line it prints on stdout to the reader as it comes,
    // and each line it prints on stderr too when those are asked for. Gives its exit status, or -1 for a
    // program that could not be started or was stopped
    int run(Command const & command, fs::path const & folder,
            std::function<void(std::string const &)> const & reader, bool errors_too = false)
    {
        std::vector<char *> words;
        for (std::string const & word : command)
            words.push_back(const_cast<char *>(word.c_str()));
        words.push_back(nullptr);

        int ends[2];
        if (pipe(ends) != 0)
            return -1;
        std::cout << std::flush;
        pid_t const child = fork();
        if (child < 0)
        {
            close(ends[0]);
            close(ends[1]);
            return -1;
        }
        if (child == 0)
        {
            close(ends[0]);
            if (dup2(ends[1], STDOUT_FILENO) >= 0 && (!errors_too || dup2(ends[1], STDERR_FILENO) >= 0) &&
                    chdir(folder.c_str()) == 0)
            {
                close(ends[1]);
                execvp(words[0], words.data());
            }
            _exit(127);
        }

        close(ends[1]);
        std::string pending;
        char block[4096];
        for (;;)
        {
            ssize_t const count = read(ends[0], block, sizeof block);
            if (count < 0 && errno == EINTR)
                continue;
            if (count <= 0)
                break;
            pending.append(block, static_cast<std::size_t>(count));
            for (std::size_t end = pending.find('\n'); end != std::string::npos; end = pending.find('\n'))
            {
                reader(pending.substr(0, end));
                pending.erase(0, end + 1);
            }
        }
        if (!pending.empty())
            reader(pending);
        close(ends[0]);

        int status{-1};
        pid_t ended;
        do
            ended = waitpid(child, &status, 0);
        while (ended < 0 && errno == EINTR);
        return ended == child && WIFEXITED(status) ? WEXITSTATUS(status) : -1;
    }


    // the first line ctest says of its version, and whether that version writes the file of its results,
    // which ctest does since 3.21
    bool writes_results(std::string & version)
    {
        if (!driver::on_path("ctest"))
            return false;
        run({"ctest", "--version"}, ".", [&](std::string const & line) {
            if (version.empty())
                version = line;
        });
        std::smatch number;
        if (!std::regex_search(version, number, std::regex{"([0-9]+)\\.([0-9]+)"}))
            return false;
        return std::make_pair(std::stoi(number[1]), std::stoi(number[2])) >= std::make_pair(3, 21);
    }


    // the tests ctest reads from the folder's list, in its order, or what is wrong
    std::string read_list(fs::path const & tests, std::vector<Test> & list)
    {
        fs::path const file = tests / "CTestTestfile.cmake";
        if (!fs::is_regular_file(file))
            return "no list of tests at " + file.string() + ": the program's install writes it";
        if (!driver::on_path("ctest"))
            return "no ctest is on the PATH: it comes with cmake, and it reads the list of the root's "
                   "tests";

        std::string said;
        int const status = run({"ctest", "--show-only=json-v1"}, tests, [&](std::string const & line) {
            said += line + "\n";
        });
        driver::Json json;
        if (status != 0 || !driver::read_json(said, json))
            return "ctest gave no list of the tests in " + tests.string() + ": ctest --show-only=json-v1 "
                   "there says why";
        for (driver::Json const & test : json.at("tests").items)
        {
            Test & read = list.emplace_back();
            read.name = test.at("name").text;
            for (driver::Json const & property : test.at("properties").items)
                if (property.at("name").text == "LABELS")
                    for (driver::Json const & label : property.at("value").items)
                        read.labels.push_back(label.text);
        }
        if (list.empty())
            return "ctest reads no test from " + file.string();
        return {};
    }


    // a name as ctest's -R matches it and nothing else
    std::string as_expression(std::string const & name)
    {
        std::string expression;
        for (char const c : name)
        {
            if (std::string{"^$.[]*+?()|\\{}"}.find(c) != std::string::npos)
                expression += '\\';
            expression += c;
        }
        return expression;
    }


    // the value of an attribute in an XML tag, or nothing
    std::string attribute(std::string const & tag, std::string const & name)
    {
        std::size_t const begin = tag.find(" " + name + "=\"");
        if (begin == std::string::npos)
            return {};
        std::size_t const from = begin + name.size() + 3, to = tag.find('"', from);
        if (to == std::string::npos)
            return {};
        std::string value = tag.substr(from, to - from);
        for (auto const & [entity, character] : std::vector<std::pair<std::string, std::string>>{
                {"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""}, {"&apos;", "'"}, {"&amp;", "&"}})
        {
            std::size_t at{0};
            while ((at = value.find(entity, at)) != std::string::npos)
                value.replace(at++, entity.size(), character);
        }
        return value;
    }


    // where a tag that begins at a place ends: its first > that stands in no attribute's value
    std::size_t tag_end(std::string const & text, std::size_t at)
    {
        bool in_value{false};
        for (; at < text.size(); ++at)
        {
            if (text[at] == '"')
                in_value = !in_value;
            else if (text[at] == '>' && !in_value)
                return at;
        }
        return std::string::npos;
    }


    // What ctest wrote of each test it ran, in the JUnit form of its --output-junit: a testcase's status
    // is run for a test that passed, fail for one that failed, and notrun for one ctest did not count.
    // Of those a test that ended with its SKIP_RETURN_CODE could not run, and every other failed without
    // starting: one whose program is missing, or whose fixture failed
    bool read_results(fs::path const & file, std::vector<Result> & results)
    {
        std::ifstream in{file};
        if (!in)
            return false;
        std::stringstream all;
        all << in.rdbuf();
        std::string const text = all.str();

        std::string const open{"<testcase "}, close{"</testcase>"}, skipped{"<skipped "};
        for (std::size_t at = text.find(open); at != std::string::npos; at = text.find(open, at + 1))
        {
            std::size_t const end = tag_end(text, at), body_end = text.find(close, at);
            if (end == std::string::npos || body_end == std::string::npos || body_end < end)
                return false;
            std::string const tag = text.substr(at, end - at), body = text.substr(end, body_end - end);
            std::string const status = attribute(tag, "status");
            std::size_t const skip = body.find(skipped);
            std::string const why = skip == std::string::npos ? "" :
                attribute(body.substr(skip, tag_end(body, skip) - skip), "message");

            Result & result = results.emplace_back();
            result.name = attribute(tag, "name");
            result.verdict = Verdict::failed::grab();
            if (status == "run")
                result.verdict = Verdict::passed::grab();
            else if (status == "notrun" && why.rfind("SKIP_RETURN_CODE", 0) == 0)
                result.verdict = Verdict::not_run::grab();
            else if (status == "notrun")
                result.why = why;
            if (result.name.empty() || status.empty())
                return false;
        }
        return true;
    }


    // a test's own folder in the root's tests, or nothing for a name that is not one name there
    fs::path folder_of(fs::path const & tests, std::string const & name)
    {
        fs::path const one{name};
        if (name.empty() || name == "." || name == ".." || one.filename() != one)
            return {};
        return tests / one;
    }


    // what a test that could not run needs: the last line it printed
    std::string needs(fs::path const & tests, std::string const & name)
    {
        std::ifstream output{tests / name / "log" / "output"};
        std::string last;
        for (std::string line; std::getline(output, line);)
            if (line.find_first_not_of(" \t\r") != std::string::npos)
                last = line;
        return last.empty() ? "it did not say what it needs" : last;
    }


    std::string line_of(fs::path const & tests, Result const & result)
    {
        std::string said = result.verdict.as_said();
        said.resize(9, ' ');
        said += result.name;
        if (result.verdict == Verdict::not_run::grab())
            said += ": " + needs(tests, result.name);
        else if (!result.why.empty())
            said += ": " + result.why;
        return said;
    }
}


int driver::list_tests()
{
    fs::path const tests = program_root() / "tests";
    std::vector<Test> list;
    std::string const problem = read_list(tests, list);
    if (!problem.empty())
    {
        std::cout << problem << std::endl;
        return 1;
    }

    std::size_t longest{0};
    for (Test const & test : list)
        longest = std::max(longest, test.name.size());
    for (Test const & test : list)
    {
        std::string line = test.name;
        if (!test.labels.empty())
            line.resize(longest + 2, ' ');
        for (std::string const & label : test.labels)
            line += label + " ";
        std::cout << line.substr(0, line.find_last_not_of(' ') + 1) << "\n";
    }
    std::cout << std::flush;
    return 0;
}


int driver::test(std::string const & which, std::string const & jobs)
{
    fs::path const tests = program_root() / "tests";
    std::string version;
    if (!writes_results(version))
    {
        std::cout << "the root's tests could not run: they need ctest 3.21 or newer, which comes with "
                  << "cmake, and " << (version.empty() ? "no ctest is on the PATH" : "this is " + version)
                  << std::endl;
        return 2;
    }
    std::vector<Test> list;
    std::string const problem = read_list(tests, list);
    if (!problem.empty())
    {
        std::cout << problem << std::endl;
        return 1;
    }

    std::vector<std::string> chosen;
    std::string expression;
    for (Test const & test : list)
        if (which.empty() || test.name == which ||
                std::find(test.labels.begin(), test.labels.end(), which) != test.labels.end())
        {
            chosen.push_back(test.name);
            expression += (expression.empty() ? "" : "|") + as_expression(test.name);
        }
    if (chosen.empty())
    {
        std::cout << "no test and no label " << which << " among the tests in " << tests.string()
                  << ": --tests lists them" << std::endl;
        return 1;
    }

    fs::path const results_file = tests / "results.xml";
    std::error_code ec;
    fs::remove(results_file, ec);
    unsigned const processors = std::max(1u, std::thread::hardware_concurrency());
    Command command{"ctest", "--output-junit", results_file.string(), "-j",
                    jobs.empty() ? std::to_string(processors) : jobs};
    if (!which.empty())
    {
        command.push_back("-R");
        command.push_back("^(" + expression + ")$");
    }

    // ctest says a line as each test ends, which is said again here in this run's words; what counts is
    // read from the file of its results once it has ended. Its other lines are said only when that file
    // can't be read
    std::vector<Result> said;
    std::string unsaid;
    std::regex const ended{"^ *([0-9]+/[0-9]+) Test +#[0-9]+: ([^ ]+) \\.* *(Passed|\\*\\*\\*([A-Za-z]+))"};
    int const status = run(command, tests, [&](std::string const & line) {
        std::smatch found;
        if (!std::regex_search(line, found, ended))
        {
            unsaid += line + "\n";
            return;
        }
        Result result{found[2], Verdict::failed::grab(), ""};
        if (found[4] == "Timeout")
            result.why = "took longer than its time";
        if (found[3] == "Passed")
            result.verdict = Verdict::passed::grab();
        else if (found[4] == "Skipped")
            result.verdict = Verdict::not_run::grab();
        std::string count = found[1];
        count.insert(0, count.size() < 9 ? 9 - count.size() : 0, ' ');
        std::cout << count << "  " << line_of(tests, result) << std::endl;
        said.push_back(result);
    }, true);

    std::vector<Result> results;
    if (!read_results(results_file, results))
    {
        std::cout << unsaid << "ctest ended with " << status << " and left no results to read in "
                  << results_file.string() << std::endl;
        return 1;
    }
    for (std::string const & name : chosen)
        if (std::none_of(results.begin(), results.end(), [&](Result const & r) { return r.name == name; }))
            results.push_back({name, Verdict::failed::grab(), "ctest left no result of it"});

    matchable::MatchBox<Verdict::Type, int> counts(0);
    for (Result & result : results)
    {
        ++counts.mut_at(result.verdict);
        auto const line = std::find_if(said.begin(), said.end(), [&](Result const & s) {
            return s.name == result.name;
        });
        if (line == said.end())
            std::cout << std::string(11, ' ') << line_of(tests, result) << std::endl;
        else if (result.why.empty() && result.verdict == line->verdict)
            result.why = line->why;
        fs::path const own = folder_of(tests, result.name);
        if (result.verdict != Verdict::failed::grab() && !own.empty())
            fs::remove_all(own / "work", ec);
    }

    std::cout << "\n" << counts.at(Verdict::passed::grab()) << " passed, "

              << counts.at(Verdict::failed::grab()) << " failed, "
              << counts.at(Verdict::not_run::grab()) << " not run\n";
    for (Verdict::Type const & verdict : {Verdict::failed::grab(), Verdict::not_run::grab()})
        for (Result const & result : results)
            if (result.verdict == verdict)
                std::cout << line_of(tests, result) << "\n";
    std::cout << "each test's output is kept in " << (tests / "<test>" / "log" / "output").string() << "\n";
    if (counts.at(Verdict::failed::grab()) > 0)
        std::cout << "a failed test that writes keeps its root in " << (tests / "<test>" / "work").string()
                  << "\n";
    std::cout << std::flush;

    if (counts.at(Verdict::failed::grab()) > 0)
        return 1;
    if (status != 0)
    {
        std::cout << unsaid << "ctest ended with " << status << " though no test failed" << std::endl;
        return 1;
    }
    return counts.at(Verdict::not_run::grab()) > 0 ? 2 : 0;
}
