// core/src/tree.cpp
#include "utree/tree.hpp"
#include "utree/filter.hpp"

#include <vector>
#include <algorithm>





namespace fs = std::filesystem;





namespace utree {
static const char* BRANCH_MID = "\xe2\x94\x9c\xe2\x94\x80\xe2\x94\x80 ";
static const char* BRANCH_LAST = "\xe2\x94\x94\xe2\x94\x80\xe2\x94\x80 ";
static const char* PIPE = "\xe2\x94\x82   ";
static const char* BLANK = "    ";





static TreeResult walk_children(
    const fs::path& dir,
    const std::string& relative_dir,
    const PatternMatcher& exclude,
    const PatternMatcher& include,
    const std::string& prefix,
    std::ostream& out,
    bool force_include
) {
    int dir_count = 0;
    int file_count = 0;

    std::vector<fs::directory_entry> entries;
    entries.reserve(64);


    for (const auto& e : fs::directory_iterator(dir)) {
        const std::string name = e.path().filename().string();
        const std::string relative_path = join_relative_path(relative_dir, name);

        if (is_entry_selected(e, name, relative_path, exclude, include, force_include)) {
            entries.push_back(e);
        }
    }


    std::sort(entries.begin(), entries.end(), [](const fs::directory_entry& a, const fs::directory_entry& b) {
        const bool a_dir = a.is_directory();
        const bool b_dir = b.is_directory();

        if (a_dir != b_dir) {
            return a_dir > b_dir;
        }

        auto lower = [](std::string s) -> std::string {
            std::transform(s.begin(), s.end(), s.begin(), ::tolower);
            return s;
        };

        return lower(a.path().filename().string()) < lower(b.path().filename().string());
    });


    for (std::size_t i=0; i < entries.size(); ++i) {
        const bool is_last = (i == entries.size() - 1);

        out << prefix
            << (is_last ? BRANCH_LAST : BRANCH_MID)
            << entries[i].path().filename().string()
            << '\n';

        if (entries[i].is_directory()) {
            const std::string child_prefix = prefix + (is_last ? BLANK : PIPE);
            const std::string entry_name = entries[i].path().filename().string();
            const std::string entry_relative_path = join_relative_path(relative_dir, entry_name);
            const bool child_force = force_include || include.matches_exactly(entry_name, entry_relative_path);
            auto [sub_dirs, sub_files] = walk_children(
                entries[i].path(),
                entry_relative_path,
                exclude,
                include,
                child_prefix,
                out,
                child_force
            );

            dir_count += 1 + sub_dirs;
            file_count += sub_files;
        } else {
            ++file_count;
        }
    }


    return {dir_count, file_count};
}


TreeResult print_tree(
    const fs::path& base,
    const std::set<std::string>& exclude,
    const std::set<std::string>& include,

    std::ostream& out
) {
    const PatternMatcher exclude_matcher(exclude);
    const PatternMatcher include_matcher(include);

    out << base.filename().string() << '\n';

    
    return walk_children(base, "", exclude_matcher, include_matcher, "", out, include_matcher.empty());
}
}