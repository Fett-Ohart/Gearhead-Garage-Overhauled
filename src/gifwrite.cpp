#include "gifwrite.h"

#include <algorithm>
#include <fstream>

#include "u8path.h"

namespace gh {
namespace {

constexpr int kR = 6, kG = 7, kB = 6;  // 252 colours

void put16(std::vector<uint8_t>& o, int v) {
    o.push_back(uint8_t(v & 255));
    o.push_back(uint8_t((v >> 8) & 255));
}

// GIF LZW with variable code sizes from 9 bits (8-bit pixels), cleared when the table fills.
struct BitOut {
    std::vector<uint8_t>& out;
    std::vector<uint8_t> block;
    uint32_t acc = 0;
    int bits = 0;
    void code(int c, int size) {
        acc |= uint32_t(c) << bits;
        bits += size;
        while (bits >= 8) { byte(uint8_t(acc & 255)); acc >>= 8; bits -= 8; }
    }
    void byte(uint8_t b) {
        block.push_back(b);
        if (block.size() == 255) flush();
    }
    void flush() {
        if (block.empty()) return;
        out.push_back(uint8_t(block.size()));
        out.insert(out.end(), block.begin(), block.end());
        block.clear();
    }
    void finish() {
        if (bits > 0) byte(uint8_t(acc & 255));
        acc = 0;
        bits = 0;
        flush();
        out.push_back(0);  // block terminator
    }
};

void lzw(std::vector<uint8_t>& out, const std::vector<uint8_t>& px) {
    constexpr int kMin = 8, kClear = 1 << kMin, kEnd = kClear + 1;
    out.push_back(kMin);
    BitOut b{out, {}};
    std::vector<int> table(size_t(4096) * 256, -1);  // (prefix code, next byte) -> code
    int size = kMin + 1, next = kEnd + 1;
    b.code(kClear, size);
    int cur = px.empty() ? 0 : px[0];
    for (size_t i = 1; i < px.size(); ++i) {
        const int k = px[i];
        const int found = table[size_t(cur) * 256 + size_t(k)];
        if (found >= 0) { cur = found; continue; }
        b.code(cur, size);
        if (next < 4096) {
            table[size_t(cur) * 256 + size_t(k)] = next++;
            if (next > (1 << size) && size < 12) ++size;
        } else {  // table full: start over
            b.code(kClear, size);
            std::fill(table.begin(), table.end(), -1);
            size = kMin + 1;
            next = kEnd + 1;
        }
        cur = k;
    }
    if (!px.empty()) b.code(cur, size);
    b.code(kEnd, size);
    b.finish();
}

}  // namespace

std::vector<uint8_t> encode_gif(const std::vector<std::vector<uint8_t>>& frames, int w, int h, int delay_cs) {
    std::vector<uint8_t> o;
    if (frames.empty() || w <= 0 || h <= 0 || w > 65535 || h > 65535) return o;
    const char* head = "GIF89a";
    o.insert(o.end(), head, head + 6);
    put16(o, w);
    put16(o, h);
    o.push_back(0xF7);  // global colour table, 8 bits, 256 entries
    o.push_back(0);
    o.push_back(0);
    for (int i = 0; i < 256; ++i) {
        const int r = i / (kG * kB), g = (i / kB) % kG, bl = i % kB;
        const bool used = i < kR * kG * kB;
        o.push_back(used ? uint8_t(r * 255 / (kR - 1)) : 0);
        o.push_back(used ? uint8_t(g * 255 / (kG - 1)) : 0);
        o.push_back(used ? uint8_t(bl * 255 / (kB - 1)) : 0);
    }
    const uint8_t loop[] = {0x21, 0xFF, 0x0B, 'N', 'E', 'T', 'S', 'C', 'A', 'P', 'E', '2', '.', '0', 0x03, 0x01, 0x00, 0x00, 0x00};
    o.insert(o.end(), loop, loop + sizeof loop);
    static const int bayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    std::vector<uint8_t> idx(size_t(w) * size_t(h));
    for (const auto& f : frames) {
        if (f.size() < size_t(w) * size_t(h) * 4) continue;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const uint8_t* p = f.data() + (size_t(y) * size_t(w) + size_t(x)) * 4;
                const float d = (float(bayer[y & 3][x & 3]) + 0.5f) / 16.0f - 0.5f;
                auto level = [&](uint8_t v, int n) { return std::clamp(int(float(v) / 255.0f * float(n - 1) + 0.5f + d * 0.9f), 0, n - 1); };
                idx[size_t(y) * size_t(w) + size_t(x)] = uint8_t(level(p[0], kR) * kG * kB + level(p[1], kG) * kB + level(p[2], kB));
            }
        const uint8_t gce[] = {0x21, 0xF9, 0x04, 0x04, uint8_t(delay_cs & 255), uint8_t((delay_cs >> 8) & 255), 0x00, 0x00};
        o.insert(o.end(), gce, gce + sizeof gce);
        o.push_back(0x2C);
        put16(o, 0);
        put16(o, 0);
        put16(o, w);
        put16(o, h);
        o.push_back(0);
        lzw(o, idx);
    }
    o.push_back(0x3B);
    return o;
}

bool write_gif(const std::string& path, const std::vector<std::vector<uint8_t>>& frames, int w, int h, int delay_cs) {
    const auto bytes = encode_gif(frames, w, h, delay_cs);
    if (bytes.empty()) return false;
    std::ofstream f(u8path(path), std::ios::binary | std::ios::trunc);
    f.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
    return bool(f);
}

}  // namespace gh
