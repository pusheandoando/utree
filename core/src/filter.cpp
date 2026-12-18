// core/src/filter.cpp
#include "utree/filter.hpp"





namespace fs = std::filesystem;





namespace utree {
static bool is_path_pattern(const std::string& pattern) {
    return pattern.find('/') != std::string::npos;
}


// Like gitignore, a pattern containing a slash is anchored to the scanned directory instead of matching a name at any depth
static std::string to_anchored_path(const std::string& pattern) {
    std::size_t begin = 0;
    std::size_t end = pattern.size();


    while (begin < end) {
        if (pattern[begin] == '/') {
            ++begin;
            continue;
        }

        if (pattern.compare(begin, 2, "./") == 0) {
            begin += 2;
            continue;
        }

        break;
    }

    while (end > begin && pattern[end - 1] == '/') {
        --end;
    }


    return pattern.substr(begin, end - begin);
}


static bool ends_with_any(const std::vector<std::string>& suffixes, const std::string& text) {
    for (const auto& suffix : suffixes) {
        if (suffix.size() <= text.size() && text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0) {
            return true;
        }
    }


    return false;
}





PatternMatcher::PatternMatcher(const std::set<std::string>& patterns) : has_patterns_(!patterns.empty()) {
    for (const auto& pattern : patterns) {
        const bool is_path = is_path_pattern(pattern);
        const std::string body = is_path ? to_anchored_path(pattern) : pattern;

        if (body.empty()) {
            continue;
        }

        if (body[0] == '*') {
            std::vector<std::string>& suffixes = is_path ? suffix_paths_ : suffix_names_;
            suffixes.push_back(body.substr(1));
        } else {
            std::unordered_set<std::string>& exact = is_path ? exact_paths_ : exact_names_;
            exact.insert(body);
        }
    }
}


bool PatternMatcher::empty() const {
    return !has_patterns_;
}


bool PatternMatcher::matches(const std::string& name, const std::string& relative_path) const {
    if (exact_names_.count(name) > 0 || exact_paths_.count(relative_path) > 0) {
        return true;
    }


    return ends_with_any(suffix_names_, name) || ends_with_any(suffix_paths_, relative_path);
}


bool PatternMatcher::matches_exactly(const std::string& name, const std::string& relative_path) const {
    return exact_names_.count(name) > 0 || exact_paths_.count(relative_path) > 0;
}





std::string join_relative_path(const std::string& parent, const std::string& name) {
    if (parent.empty()) {
        return name;
    }


    return parent + "/" + name;
}


bool subtree_has_included_content(
    const fs::path& dir,
    const std::string& relative_dir,
    const PatternMatcher& exclude,
    const PatternMatcher& include
) {
    for (const auto& e : fs::directory_iterator(dir)) {
        const std::string name = e.path().filename().string();
        const std::string relative_path = join_relative_path(relative_dir, name);

        if (exclude.matches(name, relative_path)) {
            continue;
        }

        if (e.is_regular_file()) {
            if (include.matches(name, relative_path)) {
                return true;
            }
        } else if (e.is_directory()) {
            if (include.matches_exactly(name, relative_path)) {
                return true;
            }

            if (subtree_has_included_content(e.path(), relative_path, exclude, include)) {
                return true;
            }
        }
    }


    return false;
}


bool is_entry_selected(
    const fs::directory_entry& entry,
    const std::string& name,
    const std::string& relative_path,
    const PatternMatcher& exclude,
    const PatternMatcher& include,
    bool force_include
) {
    if (exclude.matches(name, relative_path)) {
        return false;
    }

    if (entry.is_regular_file()) {
        return force_include || include.matches(name, relative_path);
    }

    if (entry.is_directory()) {
        if (force_include || include.matches_exactly(name, relative_path)) {
            return true;
        }

        return subtree_has_included_content(entry.path(), relative_path, exclude, include);
    }

    
    return true;
}
}