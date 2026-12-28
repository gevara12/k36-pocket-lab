#pragma once
#include "rules.hpp"
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <fcntl.h>
#include <unistd.h>

namespace pocket {
namespace fs = std::filesystem;
using Bytes = std::vector<uint8_t>;

// Little-endian, versioned, no native struct padding. CRC protects against
// short or torn SD writes. The previous generation remains independently usable.
inline uint32_t checkBytes(const Bytes &buf, size_t n) {
    uint32_t crc = ~0u;
    for (size_t i = 0; i < n; ++i) {
        crc ^= buf[i];
        for (int j = 0; j < 8; ++j)
            crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320u : 0u);
    }
    return ~crc;
}
// Integers have a fixed little-endian encoding. Reject out-of-range booleans
// before they can reach the game, even if the checksum was recomputed.
struct Writer {
    Bytes data;
    void put(uint64_t x, int width = 1) {
        while (width--) {
            data.push_back(x & 255);
            x >>= 8;
        }
    }
    void operator()(bool &b) { put(b); }
    void operator()(uint8_t &b) { put(b); }
    void operator()(uint32_t &u) { put(u, 4); }
    void operator()(int &v) { put(uint32_t(v), 4); }
    void operator()(uint64_t &u) { put(u, 8); }
    template <class T, size_t N> void operator()(array<T, N> &a) {
        for (T &x : a)
            (*this)(x);
    }
};
struct Reader {
    const Bytes &data;
    size_t pos = 0;
    uint64_t get(int width = 1) {
        uint64_t value = 0;
        for (int i = 0; i < width; i++)
            value |= uint64_t(data.at(pos++)) << (i * 8);
        return value;
    }
    void operator()(bool &b) {
        int n = get();
        if (n > 1)
            throw std::out_of_range("Invalid flag");
        b = n != 0;
    }
    void operator()(uint8_t &b) { b = get(); }
    void operator()(uint32_t &u) { u = get(4); }
    void operator()(int &v) { v = int32_t(get(4)); }
    void operator()(uint64_t &u) { u = get(8); }
    template <class T, size_t N> void operator()(array<T, N> &a) {
        for (T &x : a)
            (*this)(x);
    }
};
constexpr size_t maxSave = 65536;
constexpr uint32_t signature = 0x3158504b; // KPX1
template <class T> Bytes encode(const T &data, int id, uint64_t serial) {
    Writer w;
    w.put(signature, 4);
    w.put(gameId + 3);
    w.put(id);
    w.put(serial, 8);
    T copy = data;
    copy.archive(w);
    w.put(checkBytes(w.data, w.data.size()), 4);
    return w.data;
}
template <class T> bool decode(const Bytes &bytes, int id, T &data, uint64_t &serial) {
    if (bytes.size() < 18 || bytes.size() > maxSave)
        return false;
    try {
        Reader trailer{bytes, bytes.size() - 4};
        if (trailer.get(4) != checkBytes(bytes, bytes.size() - 4))
            return false;
        Reader r{bytes};
        if (r.get(4) != signature || r.get() != gameId + 3u || int(r.get()) != id)
            return false;
        auto sequence = r.get(8);
        if (!sequence || sequence > 0x7fffffffffffffffULL)
            return false;
        T copy;
        copy.archive(r);
        if (!copy.valid(id % 4) || r.pos + 4 != bytes.size())
            return false;
        data = copy;
        serial = sequence;
        return true;
    } catch (const std::out_of_range &) {
        return false;
    }
}
inline void commit(const fs::path &dest, const Bytes &bytes) {
    fs::create_directories(dest.parent_path());
    fs::path temp = dest;
    temp += ".writing";
    int fd = ::open(temp.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, 0600);
    if (fd < 0)
        throw std::runtime_error("open " + temp.string() + ": " + std::strerror(errno));
    size_t pos = 0;
    while (pos < bytes.size()) {
        ssize_t n = ::write(fd, bytes.data() + pos, bytes.size() - pos);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            break;
        pos += size_t(n);
    }
    bool ok = pos == bytes.size() && ::fsync(fd) == 0;
    if (::close(fd) != 0)
        ok = false;
    if (!ok || ::rename(temp.c_str(), dest.c_str()) != 0)
        throw std::runtime_error("commit " + dest.string() + ": " + std::strerror(errno));
    // Some removable filesystems don't implement directory fsync.
    int dir = ::open(dest.parent_path().c_str(), O_RDONLY | O_DIRECTORY);
    if (dir >= 0) {
        ::fsync(dir);
        ::close(dir);
    }
}
template <class T> struct Journal {
    T data{};
    int id = 0;
    fs::path path;
    uint64_t serial = 0;
    int current = -1;
    bool damaged = false, dirty = false, unreadable = false;
    bool exists() const { return current >= 0 || dirty; }
    fs::path file(int variant) const { return path.string() + (variant ? ".b" : ".a"); }
    void load(const fs::path &base, int key) {
        *this = {};
        path = base;
        id = key;
        for (int i = 0; i < 2; ++i) {
            auto p = file(i);
            try {
                if (!fs::exists(p))
                    continue;
                auto size = fs::file_size(p);
                Bytes buf(size > maxSave ? 0 : size);
                std::ifstream in(p, std::ios::binary);
                uint64_t v = 0;
                T candidate;
                if (!buf.empty() && !in.read(reinterpret_cast<char *>(buf.data()), buf.size())) {
                    damaged = unreadable = true;
                    continue;
                }
                if (decode(buf, key, candidate, v)) {
                    if (v > serial) {
                        data = candidate;
                        serial = v;
                        current = i;
                    }
                } else
                    damaged = true;
            } catch (const std::exception &e) {
                damaged = unreadable = true;
                std::cerr << "Load " << p << " " << e.what() << '\n';
            }
        }
        if (damaged)
            std::cerr << "Invalid save at " << path << (exists() ? " (using backup)" : " (no valid copy)")
                      << '\n';
    }
    bool save() {
        if (!dirty)
            return true;
        try {
            // A transient read error is different from a known invalid checksum.
            // Never overwrite a previously hidden, newer save.
            if (unreadable) {
                Journal<T> check;
                check.load(path, id);
                if (check.unreadable || check.serial > serial)
                    throw std::runtime_error("Read error or newer save on disk");
                unreadable = false;
            }
            int next = current == 0 ? 1 : 0;
            auto b = encode(data, id, serial + 1);
            T verify;
            uint64_t generation;
            if (!decode(b, id, verify, generation))
                throw std::runtime_error("Invalid session");
            commit(file(next), b);
            current = next;
            ++serial;
            damaged = dirty = false;
            return true;
        } catch (const std::exception &e) {
            std::cerr << "Save: " << e.what() << std::endl;
            return false;
        }
    }
};
struct Library {
    Journal<Preferences> options;
#if GAME_ID == 2
    array<Journal<Portfolio>, 3> design;
#endif
    array<array<Journal<Slot>, 4>, 3> games;
    explicit Library(const fs::path &dir, bool temporary = false) {
        if (temporary)
            return;
        options.load(dir / "options", 255);
#if GAME_ID == 2
        for (int p = 0; p < 3; ++p)
            design[p].load(dir / ("apartment-" + to_string(p + 1)), 128 + p);
#endif
        for (int player = 0; player < 3; player++)
            for (int mode = 0; mode < 4; mode++)
                games[player][mode].load(dir / ("p" + to_string(player + 1) + "-" + to_string(mode + 1)),
                                         player * 4 + mode);
    }
    bool flush() {
        bool ok = true;
        for (auto &series : games)
            for (auto &slot : series)
                ok = slot.save() && ok;
#if GAME_ID == 2
        for (auto &file : design)
            ok = file.save() && ok;
#endif
        return options.save() && ok;
    }
};
} // namespace pocket
