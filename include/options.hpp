#pragma once

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include <boost/program_options.hpp>

namespace po = boost::program_options;

// Все параметры командной строки в одной структуре.
struct Options {
    std::vector<std::string> include;   // что сканировать
    std::vector<std::string> exclude;   // что исключить
    int                      level      = -1;      // -1 = без ограничения глубины
    std::uintmax_t           min_size   = 1;       // минимальный размер файла (байт)
    std::vector<std::string> masks;                // маски имён (без учёта регистра)
    std::size_t              block_size = 1024;    // S
    std::string              hash       = "crc32"; // H
    bool                     verbose    = false;
};

// Возвращает false, если нужно просто выйти (показали --help).
// Бросает po::error при неверных параметрах.
inline bool parse_options(int argc, char** argv, Options& opt) {
    po::options_description desc("Options");
    desc.add_options()
        ("help,h", "show this help")
        ("include,i",    po::value<std::vector<std::string>>(&opt.include)->multitoken(),
            "directory to scan (can be repeated)")
        ("exclude,e",    po::value<std::vector<std::string>>(&opt.exclude)->multitoken(),
            "directory to exclude (can be repeated)")
        ("level,l",      po::value<int>(&opt.level)->default_value(-1),
            "scan depth for all directories: 0 = only the given directory, -1 = unlimited")
        ("min-size,m",   po::value<std::uintmax_t>(&opt.min_size)->default_value(1),
            "minimal file size in bytes")
        ("mask,M",       po::value<std::vector<std::string>>(&opt.masks)->multitoken(),
            "allowed file name mask, e.g. *.txt (case-insensitive, can be repeated)")
        ("block-size,S", po::value<std::size_t>(&opt.block_size)->default_value(1024),
            "block size in bytes used to read files")
        ("hash,H",       po::value<std::string>(&opt.hash)->default_value("crc32"),
            "hash algorithm: crc32 or md5")
        ("verbose,v",    po::bool_switch(&opt.verbose),
            "print statistics (blocks and bytes read) to stderr");

    po::variables_map vm;
    po::store(po::parse_command_line(argc, argv, desc), vm);

    if (vm.count("help")) {
        std::cout << "Usage: bayan [options]\n" << desc << '\n';
        return false;
    }
    po::notify(vm);

    if (opt.include.empty())
        throw po::error("at least one --include directory is required");
    if (opt.block_size == 0)
        throw po::error("--block-size must be greater than zero");
    return true;
}
