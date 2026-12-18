// core/include/utree/filter.hpp
#pragma once

#include <set>
#include <string>
#include <vector>
#include <filesystem>
#include <unordered_set>





namespace utree {
class PatternMatcher {
public:
    explicit PatternMatcher(const std::set<std::string>& patterns);

    bool empty() const;
    bool matches(const std::string& name, const std::string& relative_path) const;
    bool matches_exactly(const std::string& name, const std::string& relative_path) const;


private:
    bool has_patterns_;
    std::unordered_set<std::string> exact_names_;
    std::unordered_set<std::string> exact_paths_;
    std::vector<std::string> suffix_names_;
    std::vector<std::string> suffix_paths_;
};


std::string join_relative_path(const std::string& parent, const std::string& name);


bool subtree_has_included_content(
    const std::filesystem::path& dir,
    const std::string& relative_dir,
    const PatternMatcher& exclude,
    const PatternMatcher& include
);


bool is_entry_selected(
    const std::filesystem::directory_entry& entry,
    const std::string& name,
    const std::string& relative_path,
    const PatternMatcher& exclude,
    const PatternMatcher& include,
    bool force_include
);
}