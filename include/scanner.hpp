#pragma once

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <set>
#include <string>
#include <vector>

#include <boost/filesystem.hpp>
#include <boost/regex.hpp>

namespace fs = boost::filesystem;

struct FileEntry {
    fs::path       path;
    std::uintmax_t size;
};

// Превращает маску вида "*.txt" в регулярное выражение без учёта регистра.
inline boost::regex mask_to_regex(const std::string& mask) {
    std::string re;
    for (char c : mask) {
        switch (c) {
            case '*': re += ".*"; break;
            case '?': re += '.';  break;
            case '.': case '+': case '(': case ')': case '[': case ']':
            case '{': case '}': case '^': case '$': case '|': case '\\':
                re += '\\'; re += c; break;
            default:  re += c;
        }
    }
    return boost::regex(re, boost::regex::icase);
}

// Обходит каталоги и собирает подходящие файлы. Диск не читает: берёт только метаданные.
class Scanner {
public:
    Scanner(std::vector<fs::path> exclude, int level,
            std::uintmax_t min_size, const std::vector<std::string>& masks)
        : level_(level), min_size_(min_size) {
        boost::system::error_code ec;
        for (const auto& e : exclude) {
            fs::path p = fs::weakly_canonical(e, ec);
            if (!ec) exclude_.push_back(p);
        }
        for (const auto& m : masks) masks_.push_back(mask_to_regex(m));
    }

    std::vector<FileEntry> scan(const std::vector<fs::path>& roots) {
        for (const auto& root : roots) {
            boost::system::error_code ec;
            fs::path canon = fs::canonical(root, ec);
            if (ec || !fs::is_directory(canon, ec)) {
                std::cerr << "warning: not a directory, skipped: " << root.string() << '\n';
                continue;
            }
            walk(canon, 0);
        }
        return std::move(files_);
    }

private:
    bool is_excluded(const fs::path& p) const {
        for (const auto& ex : exclude_) {
            auto m = std::mismatch(ex.begin(), ex.end(), p.begin(), p.end());
            if (m.first == ex.end()) return true;   // ex — префикс p
        }
        return false;
    }

    bool mask_ok(const fs::path& p) const {
        if (masks_.empty()) return true;
        const std::string name = p.filename().string();
        return std::any_of(masks_.begin(), masks_.end(),
                           [&](const boost::regex& r) { return boost::regex_match(name, r); });
    }

    void walk(const fs::path& dir, int depth) {
        if (is_excluded(dir)) return;
        boost::system::error_code ec;
        for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
            const fs::path p = it->path();
            boost::system::error_code e2;
            const fs::file_status st = fs::symlink_status(p, e2);
            if (e2 || fs::is_symlink(st)) continue;          // ссылки пропускаем

            if (fs::is_directory(st)) {
                if (level_ < 0 || depth < level_) walk(p, depth + 1);
            } else if (fs::is_regular_file(st)) {
                if (is_excluded(p) || !mask_ok(p)) continue;
                const std::uintmax_t size = fs::file_size(p, e2);
                if (e2 || size < min_size_) continue;
                if (!seen_.insert(p.string()).second) continue;   // уже видели
                files_.push_back({p, size});
            }
        }
    }

    int                     level_;
    std::uintmax_t          min_size_;
    std::vector<fs::path>   exclude_;
    std::vector<boost::regex> masks_;
    std::set<std::string>   seen_;
    std::vector<FileEntry>  files_;
};
