#include <iostream>
#include <vector>

#include "duplicate_finder.hpp"
#include "hasher.hpp"
#include "options.hpp"
#include "scanner.hpp"

int main(int argc, char** argv) {
    try {
        Options opt;
        if (!parse_options(argc, argv, opt)) return 0;

        auto hasher = make_hasher(opt.hash);

        std::vector<fs::path> roots(opt.include.begin(), opt.include.end());
        std::vector<fs::path> excluded(opt.exclude.begin(), opt.exclude.end());

        Scanner scanner(excluded, opt.level, opt.min_size, opt.masks);
        const auto files = scanner.scan(roots);

        DuplicateFinder finder(*hasher, opt.block_size);
        const auto groups = finder.find(files);

        bool first = true;
        for (const auto& group : groups) {
            if (!first) std::cout << '\n';       // пустая строка между группами
            first = false;
            for (const auto& p : group) std::cout << p.string() << '\n';
        }

        if (opt.verbose) {
            std::cerr << "files scanned: " << files.size()
                      << ", groups: " << groups.size()
                      << ", blocks read: " << finder.stats().blocks_read
                      << ", bytes read: "  << finder.stats().bytes_read << '\n';
        }
        return 0;
    } catch (const po::error& e) {
        std::cerr << "error: " << e.what() << "\nTry: bayan --help\n";
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 2;
    }
}
