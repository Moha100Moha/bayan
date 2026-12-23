#pragma once

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>

#include <boost/crc.hpp>
#include <boost/uuid/detail/md5.hpp>

// Интерфейс хэш-функции H: сворачивает блок байт в короткую строку-отпечаток.
class IHasher {
public:
    virtual ~IHasher() = default;
    virtual std::string hash(const char* data, std::size_t size) const = 0;
};

// CRC-32 (вариант boost::crc_32_type: полином 0x04C11DB7, как в zip/ethernet)
class Crc32Hasher : public IHasher {
public:
    std::string hash(const char* data, std::size_t size) const override {
        boost::crc_32_type crc;
        crc.process_bytes(data, size);
        const auto value = crc.checksum();
        return std::string(reinterpret_cast<const char*>(&value), sizeof(value));
    }
};

// MD5 (boost::uuids::detail::md5)
class Md5Hasher : public IHasher {
public:
    std::string hash(const char* data, std::size_t size) const override {
        boost::uuids::detail::md5 md5;
        md5.process_bytes(data, size);
        boost::uuids::detail::md5::digest_type digest;
        md5.get_digest(digest);
        return std::string(reinterpret_cast<const char*>(&digest), sizeof(digest));
    }
};

inline std::unique_ptr<IHasher> make_hasher(std::string name) {
    std::transform(name.begin(), name.end(), name.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (name == "crc32") return std::unique_ptr<IHasher>(new Crc32Hasher());
    if (name == "md5")   return std::unique_ptr<IHasher>(new Md5Hasher());
    throw std::invalid_argument("unknown hash algorithm: " + name + " (use crc32 or md5)");
}
