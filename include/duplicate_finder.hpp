#pragma once

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <map>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "hasher.hpp"
#include "scanner.hpp"

struct Stats {
    std::uintmax_t blocks_read = 0;
    std::uintmax_t bytes_read  = 0;
};

// Ищет дубликаты, читая диск как можно меньше.
//  1) файлы разного размера не могут совпасть -> группируем по размеру (диск не читаем);
//  2) внутри группы сравниваем блок за блоком: после каждого блока группа
//     делится по хэшу, одиночки выбывают и больше не читаются;
//  3) каждый блок каждого файла читается не более одного раза.
class DuplicateFinder {
public:
    DuplicateFinder(const IHasher& hasher, std::size_t block_size)
        : hasher_(hasher), block_size_(block_size) {}

    std::vector<std::vector<fs::path>> find(const std::vector<FileEntry>& files) {
        std::map<std::uintmax_t, std::vector<fs::path>> by_size;
        for (const auto& f : files) by_size[f.size].push_back(f.path);

        std::vector<std::vector<fs::path>> result;
        for (auto& kv : by_size)
            if (kv.second.size() > 1)               // единственный файл такого размера читать не нужно
                refine(kv.first, std::move(kv.second), result);

        for (auto& g : result) std::sort(g.begin(), g.end());
        std::sort(result.begin(), result.end());
        return result;
    }

    const Stats& stats() const { return stats_; }

private:
    void refine(std::uintmax_t size, std::vector<fs::path> files,
                std::vector<std::vector<fs::path>>& out) {
        const std::uintmax_t blocks = (size + block_size_ - 1) / block_size_;

        std::vector<std::vector<fs::path>> current;
        current.push_back(std::move(files));

        for (std::uintmax_t k = 0; k < blocks && !current.empty(); ++k) {
            std::vector<std::vector<fs::path>> next;
            for (auto& group : current) {
                std::unordered_map<std::string, std::vector<fs::path>> by_hash;
                for (const auto& p : group) {
                    std::string h;
                    if (hash_block(p, k, h)) by_hash[h].push_back(p);   // нечитаемые файлы отбрасываем
                }
                for (auto& kv : by_hash)
                    if (kv.second.size() > 1) next.push_back(std::move(kv.second));
            }
            current.swap(next);
        }
        for (auto& g : current) out.push_back(std::move(g));
    }

    // Читает блок номер k (последний неполный блок дополняется нулями) и хэширует его.
    bool hash_block(const fs::path& p, std::uintmax_t k, std::string& hash) {
        std::vector<char> buf(block_size_, 0);
        std::ifstream in(p.string(), std::ios::binary);
        if (!in) return false;
        in.seekg(static_cast<std::streamoff>(k * block_size_));
        in.read(buf.data(), static_cast<std::streamsize>(block_size_));
        const std::streamsize got = in.gcount();
        ++stats_.blocks_read;
        stats_.bytes_read += static_cast<std::uintmax_t>(got);
        hash = hasher_.hash(buf.data(), buf.size());
        return true;
    }

    const IHasher& hasher_;
    std::size_t    block_size_;
    Stats          stats_;
};
