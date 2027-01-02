// nn::fs at the API level, on host files. The game imports these by name (main), so no fsp-srv IPC is involved:
//   rom:   -> the game's RomFS read in place from the player's NSP (game_image.h), else private/extract/romfs
//   save:  -> private/user/save/<mount>
//   cache: -> private/user/cache<index>
#include <cctype>
#include <algorithm>
#include <array>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <limits>
#include <set>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#if defined(_WIN32)
#include <io.h>
#else
#include <unistd.h>
#endif

#include <nx/runtime.h>

#include "game_image.h"
#include "platform.h"
#include "users.h"

namespace fs = std::filesystem;

namespace nx {

namespace {

// NX_TRACE_FS=1: every file the game opens (and the ones it looks for and does not find).
bool trace_fs() {
    static const bool on = g_trace || std::getenv("NX_TRACE_FS") != nullptr;
    return on;
}

// The last opens, newest last: a crash report that says what was being loaded (log_recent_files, read by the crash
// handlers; try_lock there, a handler must not wait for a thread that holds the lock).
constexpr size_t kRecentOps = 24;
std::mutex g_recent_lock;
struct RecentOp {
    int64_t thread = 0;
    uint64_t seq = 0;
    char text[200] = {0};
} g_recent[kRecentOps];
uint64_t g_recent_seq = 0;

void note_open(const char* what, const std::string& guest_path, const char* result) {
    std::lock_guard lk(g_recent_lock);
    RecentOp& r = g_recent[g_recent_seq % kRecentOps];
    r.thread = plat::current_thread_id();
    r.seq = ++g_recent_seq;
    std::snprintf(r.text, sizeof r.text, "%s %s: %s", what, guest_path.c_str(), result);
}

constexpr uint32_t kOk = 0;
constexpr uint32_t kPathNotFound = 0x202;       // fs 1
constexpr uint32_t kPathAlreadyExists = 0x402;  // fs 2
constexpr uint32_t kTargetNotFound = 0x2EE202;  // fs 6001-ish: generic "not mounted"

std::recursive_mutex g_fs;
std::map<std::string, fs::path> g_mounts;
// Open files: shared so a read in progress survives a close from another thread. Reads run outside g_fs (which
// only guards the tables): one global lock made every streaming thread (Bink animations, FMOD banks) wait behind
// any big read, felt as hitches.
struct CpkOverlay {
    uint64_t offset = 0;
    std::vector<uint8_t> data;
};

struct CpkPatch {
    uint64_t orig_size = 0;
    uint64_t virtual_size = 0;  // 0 = in-place overlay (file size unchanged); >0 = virtual tail appended
    std::vector<CpkOverlay> overlays;
};

struct File {
    FILE* f;
    std::string path;
    const nxi::GameImage::Entry* entry = nullptr;  // a RomFS file of the game image (f is null)
    const std::string* virt = nullptr;             // an in-memory virtual file (add_virtual_file; f is null)
    std::shared_ptr<const CpkPatch> cpk_patch;     // optional in-memory CPK overlay (e.g. crowd density)
    File(FILE* file, std::string p) : f(file), path(std::move(p)) {}
    File(const nxi::GameImage::Entry* e, std::string p) : f(nullptr), path(std::move(p)), entry(e) {}
    File(const std::string* v, std::string p) : f(nullptr), path(std::move(p)), virt(v) {}
    File(const File&) = delete;  // owns the FILE: one instance only
    File& operator=(const File&) = delete;
    ~File() {
        if (f) std::fclose(f);
    }
};
std::map<uint64_t, std::shared_ptr<File>> g_files;

// Files the runtime adds or replaces (mods): key = path under the mount point, '/' separated, lower case.
std::map<std::string, std::string> g_virtual;
std::unordered_map<std::string, std::shared_ptr<const CpkPatch>> g_cpk_patches;

int crowd_density_pct() {
    // Read the same source of truth as the Android launcher. The Android runtime also mirrors NX_* config
    // entries into the environment, but the config file is authoritative for this launcher-controlled option.
    std::string value = plat::setting("NX_NO_CROWD");
    if (value.empty()) {
        if (const char* e = std::getenv("NX_NO_CROWD")) value = e;
    }
    if (value.empty() || value == "0" || value == "false" || value == "100") return 100;
    if (value == "1" || value == "true") return 0;

    char* end = nullptr;
    const long parsed = std::strtol(value.c_str(), &end, 10);
    if (end == value.c_str() || *end != '\0') {
        log("fs: crowd density: invalid NX_NO_CROWD value '%s'; keeping 100%%", value.c_str());
        return 100;
    }
    return int(std::clamp(parsed, 0l, 100l));
}

bool cpk_iequals(const std::string& a, const char* b) {
    size_t n = std::strlen(b);
    if (a.size() != n) return false;
    for (size_t i = 0; i < n; i++) {
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
            return false;
    }
    return true;
}

bool cpk_ends_with_ci(const std::string& s, const char* suf) {
    size_t n = std::strlen(suf);
    if (s.size() < n) return false;
    size_t off = s.size() - n;
    for (size_t i = 0; i < n; i++) {
        if (std::tolower(static_cast<unsigned char>(s[off + i])) != std::tolower(static_cast<unsigned char>(suf[i])))
            return false;
    }
    return true;
}

inline uint16_t cpk_be16(const uint8_t* p) { return uint16_t(p[0] << 8 | p[1]); }
inline uint32_t cpk_be32(const uint8_t* p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
}
inline uint64_t cpk_be64(const uint8_t* p) { return (uint64_t(cpk_be32(p)) << 32) | cpk_be32(p + 4); }
inline uint32_t cpk_le32(const uint8_t* p) {
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}
inline uint64_t cpk_le64(const uint8_t* p) { return uint64_t(cpk_le32(p)) | (uint64_t(cpk_le32(p + 4)) << 32); }
inline void cpk_put_be32(uint8_t* p, uint32_t v) {
    p[0] = uint8_t(v >> 24), p[1] = uint8_t(v >> 16), p[2] = uint8_t(v >> 8), p[3] = uint8_t(v);
}
inline void cpk_put_be64(uint8_t* p, uint64_t v) { cpk_put_be32(p, uint32_t(v >> 32)), cpk_put_be32(p + 4, uint32_t(v)); }

void cpk_xor_utf(std::vector<uint8_t>& d) {
    uint32_t m = 0x655F;
    for (uint8_t& b : d) b ^= uint8_t(m), m = m * 0x4115u;
}

uint32_t cpk_crc32(const uint8_t* p, size_t n) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++) {
        crc ^= p[i];
        for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

bool cpk_crilayla_decompress(const std::vector<uint8_t>& src, std::vector<uint8_t>& out) {
    if (src.size() < 0x110 || std::memcmp(src.data(), "CRILAYLA", 8) != 0) return false;
    const uint32_t usize = cpk_le32(src.data() + 8);
    const uint32_t hoff = cpk_le32(src.data() + 12);
    if (0x10 + uint64_t(hoff) + 0x100 > src.size() || usize > (16u << 20)) return false;
    out.assign(size_t(usize) + 0x100, 0);
    std::memcpy(out.data(), src.data() + 0x10 + hoff, 0x100);
    int64_t pos = int64_t(src.size()) - 0x100 - 1;
    uint32_t bits = 0;
    int nbits = 0;
    bool ok = true;
    auto get = [&](int n) -> uint32_t {
        uint32_t v = 0;
        while (n) {
            if (nbits == 0) {
                if (pos < 0) {
                    ok = false;
                    return 0;
                }
                bits = src[size_t(pos--)];
                nbits = 8;
            }
            int take = std::min(n, nbits);
            v = (v << take) | ((bits >> (nbits - take)) & ((1u << take) - 1));
            nbits -= take, n -= take;
        }
        return v;
    };
    int64_t w = int64_t(usize) + 0x100 - 1;
    while (w >= 0x100 && ok) {
        if (get(1)) {
            int64_t back = int64_t(get(13)) + 3;
            uint32_t length = 3;
            static const int lbits[4] = {2, 3, 5, 8};
            bool more = true;
            for (int lb : lbits) {
                uint32_t v = get(lb);
                length += v;
                if (v != (1u << lb) - 1u) {
                    more = false;
                    break;
                }
            }
            while (more && ok) {
                uint32_t v = get(8);
                length += v;
                more = (v == 0xFFu);
            }
            for (uint32_t k = 0; k < length && w >= 0x100; k++, w--) {
                if (w + back >= int64_t(out.size())) return false;
                out[size_t(w)] = out[size_t(w + back)];
            }
        } else {
            out[size_t(w--)] = uint8_t(get(8));
        }
    }
    return ok;
}

size_t cpk_utf_type_size(int t) {
    switch (t) {
        case 0: case 1: return 1;
        case 2: case 3: return 2;
        case 4: case 5: case 8: case 0xA: return 4;
        case 6: case 7: case 9: case 0xB: return 8;
        default: return 0;
    }
}

uint64_t cpk_utf_read_uint(const uint8_t* p, int t) {
    switch (t) {
        case 0: case 1: return p[0];
        case 2: case 3: return cpk_be16(p);
        case 4: case 5: case 8: return cpk_be32(p);
        case 6: case 7: case 9: return cpk_be64(p);
        default: return 0;
    }
}

bool cpk_utf_write_uint(uint8_t* p, int t, uint64_t v) {
    switch (t) {
        case 4: case 5: cpk_put_be32(p, uint32_t(v)); return true;
        case 6: case 7: cpk_put_be64(p, v); return true;
        default: return false;
    }
}

void attach_cpk_crowd_patch(File& file) {
    const int pct = crowd_density_pct();
    if (pct >= 100 || !cpk_ends_with_ci(file.path, ".cpk")) return;
    uint64_t orig_size = 0;
    if (file.entry) {
        orig_size = file.entry->size;
    } else if (file.f) {
        int64_t cur = plat::ftell64(file.f);
        plat::fseek64(file.f, 0, SEEK_END);
        int64_t end = plat::ftell64(file.f);
        plat::fseek64(file.f, cur, SEEK_SET);
        if (end > 0) orig_size = uint64_t(end);
    }
    if (orig_size < 0x40) {
        log("fs: crowd density: skipped %s (invalid CPK size %llu)", file.path.c_str(),
            static_cast<unsigned long long>(orig_size));
        return;
    }
    log("fs: crowd density: inspecting %s (%llu bytes, target %d%%)", file.path.c_str(),
        static_cast<unsigned long long>(orig_size), pct);

    std::string cache_key = file.path + "#" + std::to_string(orig_size) + "#" + std::to_string(pct);
    for (char& ch : cache_key) ch = char(std::tolower(static_cast<unsigned char>(ch)));
    if (auto it = g_cpk_patches.find(cache_key); it != g_cpk_patches.end()) {
        file.cpk_patch = it->second;
        return;
    }
    g_cpk_patches[cache_key] = nullptr;

    auto raw_read = [&](uint64_t off, void* dst, size_t n) -> bool {
        if (off + n > orig_size) return false;
        uint64_t got = file.entry ? game_image()->read(*file.entry, off, dst, n)
                                  : plat::read_at(file.f, int64_t(off), dst, n);
        return got == n;
    };

    auto read_block = [&](uint64_t off, const char* magic, std::vector<uint8_t>& out, bool& was_obf) -> bool {
        uint8_t head[16];
        if (!raw_read(off, head, 16)) {
            log("fs: crowd density: %s block header is outside %s", magic, file.path.c_str());
            return false;
        }
        if (std::memcmp(head, magic, 4) != 0) {
            log("fs: crowd density: expected %s block at 0x%llx in %s", magic,
                static_cast<unsigned long long>(off), file.path.c_str());
            return false;
        }
        const uint64_t sz = cpk_le64(head + 8);
        if (sz < 0x20 || sz > (64ull << 20)) {
            log("fs: crowd density: invalid %s block size %llu in %s", magic,
                static_cast<unsigned long long>(sz), file.path.c_str());
            return false;
        }
        out.resize(size_t(sz));
        if (!raw_read(off + 16, out.data(), out.size())) {
            log("fs: crowd density: truncated %s block in %s", magic, file.path.c_str());
            return false;
        }
        was_obf = (std::memcmp(out.data(), "@UTF", 4) != 0);
        if (was_obf) {
            cpk_xor_utf(out);
            if (std::memcmp(out.data(), "@UTF", 4) != 0) {
                log("fs: crowd density: invalid encrypted @UTF data in %s (%s block)", file.path.c_str(), magic);
                return false;
            }
        }
        return true;
    };

    std::vector<uint8_t> hdr_buf;
    bool hdr_obf = false;
    if (!read_block(0, "CPK ", hdr_buf, hdr_obf)) return;

    auto parse_utf_header = [](const std::vector<uint8_t>& d, size_t& rows_off, size_t& strings_off,
                               uint16_t& ncols, uint16_t& row_len, uint32_t& nrows) -> bool {
        if (d.size() < 0x20) return false;
        const uint8_t* p = d.data();
        rows_off = 8u + cpk_be16(p + 10);
        strings_off = 8u + cpk_be32(p + 12);
        ncols = cpk_be16(p + 24);
        row_len = cpk_be16(p + 26);
        nrows = cpk_be32(p + 28);
        if (strings_off >= d.size()) return false;
        if (nrows > 0 && (rows_off + uint64_t(nrows) * row_len > d.size())) return false;
        return true;
    };
    auto utf_cstr = [](const std::vector<uint8_t>& d, size_t strings_off, uint32_t o, std::string& out) -> bool {
        size_t s = strings_off + o;
        if (s >= d.size()) return false;
        size_t e = s;
        while (e < d.size() && d[e] != 0) e++;
        out.assign(reinterpret_cast<const char*>(d.data() + s), e - s);
        return true;
    };

    uint64_t toc_off = 0, content_off = 0, content_size = 0;
    size_t content_size_pos = 0;
    int content_size_type = 0;
    {
        size_t rows_off = 0, strings_off = 0;
        uint16_t ncols = 0, row_len = 0;
        uint32_t nrows = 0;
        if (!parse_utf_header(hdr_buf, rows_off, strings_off, ncols, row_len, nrows) || nrows < 1) {
            log("fs: crowd density: invalid CPK header @UTF table in %s", file.path.c_str());
            return;
        }
        size_t pos = 0x20, rpos = rows_off;
        for (uint16_t i = 0; i < ncols; i++) {
            if (pos + 5 > hdr_buf.size()) return;
            uint8_t flags = hdr_buf[pos];
            std::string cname;
            if (!utf_cstr(hdr_buf, strings_off, cpk_be32(hdr_buf.data() + pos + 1), cname)) return;
            pos += 5;
            int storage = flags & 0xF0, type = flags & 0x0F;
            size_t tsz = cpk_utf_type_size(type);
            if (!tsz) return;
            uint64_t val = 0;
            size_t vpos = 0;
            bool has_val = false;
            if (storage == 0x30) {
                if (pos + tsz > hdr_buf.size()) return;
                vpos = pos;
                val = cpk_utf_read_uint(hdr_buf.data() + pos, type);
                pos += tsz;
                has_val = true;
            } else if (storage == 0x50) {
                if (rpos + tsz > hdr_buf.size()) return;
                vpos = rpos;
                val = cpk_utf_read_uint(hdr_buf.data() + rpos, type);
                rpos += tsz;
                has_val = true;
            }
            if (has_val) {
                if (cname == "TocOffset") toc_off = val;
                else if (cname == "ContentOffset") content_off = val;
                else if (cname == "ContentSize") {
                    content_size = val;
                    content_size_pos = vpos;
                    content_size_type = type;
                }
            }
        }
    }
    if (!toc_off) {
        log("fs: crowd density: CPK header has no TOC offset in %s", file.path.c_str());
        return;
    }
    const uint64_t base = content_off ? std::min(toc_off, content_off) : toc_off;

    std::vector<uint8_t> toc_buf;
    bool toc_obf = false;
    if (!read_block(toc_off, "TOC ", toc_buf, toc_obf)) return;

    size_t rows_off = 0, strings_off = 0;
    uint16_t ncols = 0, row_len = 0;
    uint32_t nrows = 0;
    if (!parse_utf_header(toc_buf, rows_off, strings_off, ncols, row_len, nrows) || nrows == 0) {
        log("fs: crowd density: invalid TOC @UTF table in %s", file.path.c_str());
        return;
    }

    struct ColDesc {
        std::string name;
        int storage = 0, type = 0;
        size_t row_off = 0;
        uint64_t const_u = 0;
        std::string const_s;
    };
    std::vector<ColDesc> cols;
    cols.reserve(ncols);
    size_t pos = 0x20, cur_row_off = 0;
    for (uint16_t i = 0; i < ncols; i++) {
        if (pos + 5 > toc_buf.size()) return;
        uint8_t flags = toc_buf[pos];
        ColDesc cd;
        if (!utf_cstr(toc_buf, strings_off, cpk_be32(toc_buf.data() + pos + 1), cd.name)) return;
        pos += 5;
        cd.storage = flags & 0xF0;
        cd.type = flags & 0x0F;
        size_t tsz = cpk_utf_type_size(cd.type);
        if (!tsz) return;
        if (cd.storage == 0x30) {
            if (pos + tsz > toc_buf.size()) return;
            if (cd.type == 0xA) {
                if (!utf_cstr(toc_buf, strings_off, cpk_be32(toc_buf.data() + pos), cd.const_s)) return;
            } else {
                cd.const_u = cpk_utf_read_uint(toc_buf.data() + pos, cd.type);
            }
            pos += tsz;
        } else if (cd.storage == 0x50) {
            cd.row_off = cur_row_off;
            cur_row_off += tsz;
        }
        cols.push_back(std::move(cd));
    }

    int col_fname = -1, col_off = -1, col_size = -1, col_ext = -1, col_crc = -1;
    for (size_t i = 0; i < cols.size(); i++) {
        if (cols[i].name == "FileName") col_fname = int(i);
        else if (cols[i].name == "FileOffset") col_off = int(i);
        else if (cols[i].name == "FileSize") col_size = int(i);
        else if (cols[i].name == "ExtractSize") col_ext = int(i);
        else if (cols[i].name == "CRC") col_crc = int(i);
    }
    if (col_fname < 0 || col_off < 0 || col_size < 0) return;

    auto read_col_u = [&](size_t rbase, int ci) -> uint64_t {
        if (ci < 0) return 0;
        const ColDesc& c = cols[size_t(ci)];
        if (c.storage == 0x30) return c.const_u;
        if (c.storage == 0x50) return cpk_utf_read_uint(toc_buf.data() + rbase + c.row_off, c.type);
        return 0;
    };

    bool found_crowd_unit = false;
    for (uint32_t r = 0; r < nrows; r++) {
        const size_t rbase = rows_off + size_t(r) * row_len;
        std::string fname;
        const ColDesc& cf = cols[size_t(col_fname)];
        if (cf.storage == 0x30) {
            fname = cf.const_s;
        } else if (cf.storage == 0x50 && cf.type == 0xA) {
            if (!utf_cstr(toc_buf, strings_off, cpk_be32(toc_buf.data() + rbase + cf.row_off), fname)) continue;
        } else {
            continue;
        }
        if (!cpk_iequals(fname, "RESRCCROWDUNIT.BIN")) continue;
        found_crowd_unit = true;

        const uint64_t f_off = base + read_col_u(rbase, col_off);
        const uint64_t f_size = read_col_u(rbase, col_size);
        const uint64_t f_crc = read_col_u(rbase, col_crc);
        if (f_size < 16 || f_size > (4ull << 20)) {
            log("fs: crowd density: invalid RESRCCROWDUNIT.BIN size %llu in %s",
                static_cast<unsigned long long>(f_size), file.path.c_str());
            return;
        }

        std::vector<uint8_t> raw(static_cast<size_t>(f_size));
        if (!raw_read(f_off, raw.data(), raw.size())) {
            log("fs: crowd density: cannot read RESRCCROWDUNIT.BIN at 0x%llx in %s",
                static_cast<unsigned long long>(f_off), file.path.c_str());
            return;
        }

        const bool compressed = (raw.size() >= 0x110 && std::memcmp(raw.data(), "CRILAYLA", 8) == 0);
        std::vector<uint8_t> bin;
        if (compressed) {
            if (!cpk_crilayla_decompress(raw, bin)) {
                log("fs: crowd density: CRILAYLA decompress failed in %s", file.path.c_str());
                return;
            }
        } else {
            bin = std::move(raw);
        }

        if (bin.size() < 16 || cpk_be32(bin.data()) != 0x14052900u) {
            log("fs: crowd density: unexpected RESRCCROWDUNIT.BIN header in %s (size=%zu)",
                file.path.c_str(), bin.size());
            return;
        }
        const uint32_t unit_count = cpk_be32(bin.data() + 4);
        if (unit_count == 0 || unit_count > 100000u) return;

        // RESRCCROWDUNIT.BIN has variable-length units: 16-byte unit header followed
        // by npc_count records of 0xB0 bytes each. Density is applied per NPC, not per unit.
        std::vector<uint8_t> rebuilt;
        rebuilt.reserve(pct == 0 ? (16u + size_t(unit_count) * 16u) : bin.size());
        rebuilt.insert(rebuilt.end(), bin.data(), bin.data() + 16);

        uint32_t total_npcs = 0, kept_npcs = 0;
        size_t uoff = 16;
        std::vector<uint8_t> kept_idx;
        for (uint32_t i = 0; i < unit_count; i++) {
            if (uoff + 16u > bin.size()) return;
            const uint8_t* hdr = bin.data() + uoff;
            const uint8_t n_npc = hdr[2];
            const size_t children_bytes = size_t(n_npc) * 0xB0u;
            if (uoff + 16u + children_bytes > bin.size()) return;

            uint8_t out_hdr[16];
            std::memcpy(out_hdr, hdr, 16);
            if (pct == 0) {
                out_hdr[2] = 0;
                out_hdr[3] = 0;
                out_hdr[4] = out_hdr[5] = out_hdr[6] = out_hdr[7] = 0;
                out_hdr[8] = 0x3F;
                out_hdr[9] = 0x80;
                out_hdr[10] = 0x00;
                out_hdr[11] = 0x00;
                rebuilt.insert(rebuilt.end(), out_hdr, out_hdr + 16);
                total_npcs += n_npc;
            } else {
                kept_idx.clear();
                kept_idx.reserve(n_npc);
                for (uint8_t k = 0; k < n_npc; k++) {
                    const bool keep = ((uint64_t(total_npcs) * uint64_t(pct)) % 100ull) < uint64_t(pct);
                    total_npcs++;
                    if (keep) kept_idx.push_back(k);
                }
                if (kept_idx.empty()) {
                    out_hdr[2] = 0;
                    out_hdr[3] = 0;
                    out_hdr[4] = out_hdr[5] = out_hdr[6] = out_hdr[7] = 0;
                    out_hdr[8] = 0x3F;
                    out_hdr[9] = 0x80;
                    out_hdr[10] = 0x00;
                    out_hdr[11] = 0x00;
                    rebuilt.insert(rebuilt.end(), out_hdr, out_hdr + 16);
                } else {
                    out_hdr[2] = uint8_t(kept_idx.size());
                    rebuilt.insert(rebuilt.end(), out_hdr, out_hdr + 16);
                    for (uint8_t k : kept_idx) {
                        const uint8_t* rec = bin.data() + uoff + 16u + size_t(k) * 0xB0u;
                        rebuilt.insert(rebuilt.end(), rec, rec + 0xB0u);
                    }
                    kept_npcs += uint32_t(kept_idx.size());
                }
            }
            uoff += 16u + children_bytes;
        }
        if (uoff != bin.size()) return;

        auto patch = std::make_shared<CpkPatch>();
        patch->orig_size = orig_size;
        const size_t patched_sz = rebuilt.size();
        const bool in_place = (patched_sz <= f_size);
        bool need_toc_overlay = false;
        if (in_place) {
            if (cols[size_t(col_size)].storage != 0x50) return;
            if (!cpk_utf_write_uint(toc_buf.data() + rbase + cols[size_t(col_size)].row_off,
                                    cols[size_t(col_size)].type, patched_sz)) return;
            if (col_ext >= 0 && cols[size_t(col_ext)].storage == 0x50) {
                cpk_utf_write_uint(toc_buf.data() + rbase + cols[size_t(col_ext)].row_off,
                                   cols[size_t(col_ext)].type, patched_sz);
            }
            if (col_crc >= 0 && f_crc != 0 && cols[size_t(col_crc)].storage == 0x50) {
                cpk_utf_write_uint(toc_buf.data() + rbase + cols[size_t(col_crc)].row_off,
                                   cols[size_t(col_crc)].type, cpk_crc32(rebuilt.data(), patched_sz));
            }
            patch->overlays.push_back({f_off, std::move(rebuilt)});
            need_toc_overlay = true;
        } else {
            if (cols[size_t(col_off)].storage != 0x50 || cols[size_t(col_size)].storage != 0x50) return;
            const uint64_t virt_off = (orig_size + 2047ull) & ~2047ull;
            if (virt_off < base) return;
            if (!cpk_utf_write_uint(toc_buf.data() + rbase + cols[size_t(col_off)].row_off,
                                    cols[size_t(col_off)].type, virt_off - base) ||
                !cpk_utf_write_uint(toc_buf.data() + rbase + cols[size_t(col_size)].row_off,
                                    cols[size_t(col_size)].type, patched_sz)) return;
            if (col_ext >= 0 && cols[size_t(col_ext)].storage == 0x50) {
                cpk_utf_write_uint(toc_buf.data() + rbase + cols[size_t(col_ext)].row_off,
                                   cols[size_t(col_ext)].type, patched_sz);
            }
            if (col_crc >= 0 && f_crc != 0 && cols[size_t(col_crc)].storage == 0x50) {
                cpk_utf_write_uint(toc_buf.data() + rbase + cols[size_t(col_crc)].row_off,
                                   cols[size_t(col_crc)].type, cpk_crc32(rebuilt.data(), patched_sz));
            }
            patch->virtual_size = virt_off + patched_sz;
            patch->overlays.push_back({virt_off, std::move(rebuilt)});
            if (content_off > 0 && content_size_pos > 0 && patch->virtual_size > content_off + content_size) {
                if (cpk_utf_write_uint(hdr_buf.data() + content_size_pos, content_size_type,
                                       patch->virtual_size - content_off)) {
                    if (hdr_obf) cpk_xor_utf(hdr_buf);
                    patch->overlays.push_back({16ull, std::move(hdr_buf)});
                }
            }
            need_toc_overlay = true;
        }
        if (need_toc_overlay) {
            if (toc_obf) cpk_xor_utf(toc_buf);
            patch->overlays.push_back({toc_off + 16, std::move(toc_buf)});
        }

        g_cpk_patches[cache_key] = patch;
        file.cpk_patch = patch;
        log("fs: crowd density %d%% in %s: kept %u/%u NPCs across %u units (%zu B, in_place=%d)",
            pct, file.path.c_str(), kept_npcs, total_npcs, unit_count, patched_sz, int(in_place));
        return;

    }
    if (!found_crowd_unit) {
        log("fs: crowd density: RESRCCROWDUNIT.BIN not found in %s", file.path.c_str());
    }
}

std::string virtual_key(const fs::path& p) {
    auto g = p.lexically_normal().generic_u8string();
    std::string s(g.begin(), g.end());
    for (char& ch : s) ch = char(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}

std::string utf8(const fs::path& p) {
    auto s = p.u8string();
    return std::string(s.begin(), s.end());
}

// The virtual file whose key matches the path or whose key the path ends with, or nullptr.
const std::string* find_virtual_str(const std::string& path_str) {
    if (g_virtual.empty() || path_str.empty()) return nullptr;
    std::string k = virtual_key(fs::u8path(path_str));
    for (const auto& [key, data] : g_virtual) {
        if (k == key) return &data;
        if (k.size() > key.size() && k.compare(k.size() - key.size(), key.size(), key) == 0) {
            char prev = k[k.size() - key.size() - 1];
            if (prev == '/' || prev == '\\' || prev == ':') return &data;
        }
    }
    return nullptr;
}

const std::string* find_virtual(const fs::path& resolved) {
    if (resolved.empty()) return nullptr;
    return find_virtual_str(utf8(resolved));
}
struct Dir {
    std::vector<fs::directory_entry> entries;
    std::vector<std::pair<std::string, nxi::GameImage::Entry>> image;  // a folder of the game image's RomFS
    bool from_image = false;
    size_t pos = 0;
    size_t count() const { return from_image ? image.size() : entries.size(); }
};
std::map<uint64_t, Dir> g_dirs;
uint64_t g_next = 1;

fs::path data_root() { return fs::u8path(plat::data_root()); }

std::string cstr(uint64_t p) { return p ? std::string(reinterpret_cast<const char*>(p)) : std::string(); }

// Mounts served from the game image (the RomFS read in place). They keep a host folder in g_mounts too, only so the
// runtime's virtual files (add_virtual_file) still match their paths.
std::map<std::string, bool> g_image_mounts;
fs::path mod_file(const std::string& rel);

// Multi-CPK declarations are used by resolve() before the mod scanner definitions below.
std::atomic<bool> g_multi_cpk_active{false};
bool is_patch_cpk_rel(const std::string& rel);
bool game_patch_cpk_exists();
fs::path costume_cpk_path();

// "mount:/a/b" -> host path; empty when the mount is unknown.
fs::path resolve(const std::string& guest) {
    auto colon = guest.find(':');
    if (colon == std::string::npos) return {};
    std::string m = guest.substr(0, colon);
    auto it = g_mounts.find(m);
    if (it == g_mounts.end()) return {};
    std::string rest = guest.substr(colon + 1);
    while (!rest.empty() && (rest[0] == '/' || rest[0] == '\\')) rest.erase(0, 1);
    if (m == "rom" || g_image_mounts.count(m)) {
        if (g_multi_cpk_active.load(std::memory_order_acquire) && is_patch_cpk_rel(rest)) {
            if (!game_patch_cpk_exists()) {
                const fs::path generated = costume_cpk_path();
                std::error_code ec;
                if (fs::is_regular_file(generated, ec)) return generated;
                if (fs::path mp = mod_file(rest); !mp.empty()) return mp;
            }
        } else if (fs::path mp = mod_file(rest); !mp.empty()) {
            return mp;
        }
    }
    return it->second / fs::u8path(rest);
}

void mount(const std::string& name, const fs::path& p) {
    fs::create_directories(p);
    g_mounts[name] = p;
    log("fs: mounted %s: -> %s", name.c_str(), p.string().c_str());
}

// The RomFS path of `guest` when its mount is served from the game image.
bool image_rel(const std::string& guest, std::string& rel) {
    auto colon = guest.find(':');
    if (colon == std::string::npos || !g_image_mounts.count(guest.substr(0, colon))) return false;
    rel = game_image_path(guest.substr(colon + 1));
    return true;
}

// ---- mods (LayeredFS style) -----------------------------------------------------------------------------------
// <data folder>/mods/<ModName>/romfs/<same path as in the game's RomFS>. A file there replaces the game's file of the
// same path (or adds one). Folders whose name starts with '.' or '_' are ignored (rename to _Name to disable a mod).
// Mods use mods/.load_order (highest priority first); the last root in g_mod_roots wins conflicts.
// Without a load-order file, the previous alphabetical ordering is retained.
// Callers hold g_fs.
std::vector<fs::path> g_mod_roots;  // low priority first
ModRootsCallback g_mod_roots_callback;
ModFileResolver g_mod_file_resolver;
const nxi::GameImage::Entry kModDir{0, 0, true};
bool g_cpk_hook_attempted = false;
uint64_t g_original_cpk_bind = 0;
std::mutex g_cpk_bind_lock;
std::unordered_map<uint64_t, bool> g_cpk_bound_binders;

bool is_patch_cpk_rel(const std::string& rel) {
    std::string key = rel;
    for (char& ch : key) {
        if (ch == '\\') ch = '/';
        ch = char(std::tolower(static_cast<unsigned char>(ch)));
    }
    return key == "cpk/patch1.cpk";
}

bool game_patch_cpk_exists() {
    if (const nxi::GameImage* img = game_image()) {
        const auto* e = img->find("CPK/PATCH1.CPK");
        if (!e) e = img->find("cpk/patch1.cpk");
        if (e && !e->dir) return true;
    }
    std::error_code ec;
    const fs::path extracted = find_case_insensitive(data_root() / "extract" / "romfs", "CPK/PATCH1.CPK");
    return !extracted.empty() && fs::is_regular_file(extracted, ec);
}

fs::path find_case_insensitive(const fs::path& base, const std::string& rel) {
    fs::path current = base;
    size_t start = 0;
    std::error_code ec;
    while (start < rel.size()) {
        size_t next = rel.find('/', start);
        std::string part = (next == std::string::npos) ? rel.substr(start) : rel.substr(start, next - start);
        start = (next == std::string::npos) ? rel.size() : next + 1;
        if (part.empty()) continue;

        fs::path direct = current / fs::u8path(part);
        if (fs::exists(direct, ec)) {
            current = direct;
            continue;
        }
        bool found = false;
        if (fs::is_directory(current, ec)) {
            for (auto& entry : fs::directory_iterator(current, ec)) {
                auto name_u8 = entry.path().filename().u8string();
                std::string name(name_u8.begin(), name_u8.end());
                if (name.size() == part.size()) {
                    bool match = true;
                    for (size_t i = 0; i < name.size(); i++) {
                        if (std::tolower(static_cast<unsigned char>(name[i])) !=
                            std::tolower(static_cast<unsigned char>(part[i]))) {
                            match = false;
                            break;
                        }
                    }
                    if (match) {
                        current = entry.path();
                        found = true;
                        break;
                    }
                }
            }
        }
        if (!found) return {};
    }
    return current;
}

void scan_mods() {
    g_mod_roots.clear();
    std::error_code ec;
    fs::path root = data_root() / "mods";
    std::vector<fs::path> found;

    // Check direct mods/romfs (Atmosphere layout dropped directly into mods/)
    if (fs::is_directory(root / "romfs", ec)) {
        found.push_back(root / "romfs");
    }

    // Check atmosphere/contents/<title_id>/romfs
    fs::path atmos = data_root() / "atmosphere" / "contents";
    if (fs::is_directory(atmos, ec)) {
        for (auto& e : fs::directory_iterator(atmos, ec)) {
            if (e.is_directory(ec) && fs::is_directory(e.path() / "romfs", ec))
                found.push_back(e.path() / "romfs");
        }
    }

    // Check mods/<ModName>...
    if (fs::is_directory(root, ec)) {
        for (auto& e : fs::directory_iterator(root, ec)) {
            if (!e.is_directory(ec)) continue;
            auto u8 = e.path().filename().u8string();
            std::string name(u8.begin(), u8.end());
            if (name.empty() || name[0] == '.' || name[0] == '_') continue;
            // The launcher stores per-mod state in <mods>/<name>/.disabled.
            // Disabled mods must be excluded from both loose-file LayeredFS and CPK binding.
            if (fs::is_regular_file(e.path() / ".disabled", ec)) {
                log("fs: mod disabled: %s", name.c_str());
                continue;
            }
            if (name == "romfs" || name == "exefs") continue;
            if (fs::is_directory(e.path() / "romfs", ec)) {
                found.push_back(e.path() / "romfs");
            } else if (fs::is_directory(e.path() / "CPK", ec) || fs::is_directory(e.path() / "cpk", ec) ||
                       fs::is_directory(e.path() / "sound", ec) || fs::is_directory(e.path() / "movie", ec) ||
                       fs::is_directory(e.path() / "field", ec) || fs::is_directory(e.path() / "app_config", ec) ||
                       fs::is_directory(e.path() / "costumes", ec) || fs::is_directory(e.path() / "characters", ec) ||
                       fs::is_directory(e.path() / "bind", ec)) {
                found.push_back(e.path());
            }
        }
    }

    std::sort(found.begin(), found.end());
    found.erase(std::unique(found.begin(), found.end()), found.end());

    // Reorder launcher-managed mods. The order file lists highest priority first,
    // while mod_file() searches g_mod_roots in reverse.
    fs::path order_file = root / ".load_order";
    if (fs::is_regular_file(order_file, ec)) {
        std::map<std::string, fs::path> managed;
        std::vector<fs::path> other_roots;
        for (const auto& mod_root : found) {
            fs::path parent = mod_root.parent_path();
            auto leaf_u8 = mod_root.filename().u8string();
            std::string leaf(leaf_u8.begin(), leaf_u8.end());
            if (parent.parent_path() == root && leaf == "romfs") {
                auto name_u8 = parent.filename().u8string();
                managed.emplace(std::string(name_u8.begin(), name_u8.end()), mod_root);
            } else if (parent == root && leaf != "romfs" && leaf != "exefs") {
                managed.emplace(leaf, mod_root);
            } else {
                other_roots.push_back(mod_root);
            }
        }

        std::vector<fs::path> ordered;
        ordered.insert(ordered.end(), other_roots.begin(), other_roots.end());
        std::vector<std::string> priority;
        std::ifstream order_stream(order_file);
        std::string line;
        while (std::getline(order_stream, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty() || line[0] == '.' || line[0] == '_' ||
                line.find('/') != std::string::npos || line.find('\\') != std::string::npos ||
                line == "." || line == "..") {
                continue;
            }
            priority.push_back(line);
        }

        // Reverse the persisted order so the highest-priority mod is searched first.
        for (auto it = priority.rbegin(); it != priority.rend(); ++it) {
            auto found_mod = managed.find(*it);
            if (found_mod != managed.end()) {
                ordered.push_back(found_mod->second);
                managed.erase(found_mod);
            }
        }
        // New folders not yet present in the order file remain active deterministically.
        for (const auto& entry : managed) ordered.push_back(entry.second);
        found = std::move(ordered);
    }

    g_mod_roots = std::move(found);
    for (auto& r : g_mod_roots) log("fs: mod active: %s", r.string().c_str());

    g_cpk_patches.clear();
    const int crowd_pct = crowd_density_pct();
    if (crowd_pct < 100) {
        const std::string crowd_setting = plat::setting("NX_NO_CROWD");
        log("fs: crowd density set to %d%% (config NX_NO_CROWD=%s, env=%s): native CPK RESRCCROWDUNIT.BIN patching enabled",
            crowd_pct, crowd_setting.c_str(),
            std::getenv("NX_NO_CROWD") ? std::getenv("NX_NO_CROWD") : "");
        // Optional legacy fallback (NX_NO_CROWD_LEGACY_MOD=1) to mount _NoCrowdsAndroid when crowd_pct == 0.
        const char* legacy_mod = std::getenv("NX_NO_CROWD_LEGACY_MOD");
        if (crowd_pct == 0 && legacy_mod && legacy_mod[0] == '1') {
            fs::path nc_dir = root / "_NoCrowdsAndroid";
            if (!fs::is_directory(nc_dir, ec)) nc_dir = root / "NoCrowdsAndroid";
            if (fs::is_directory(nc_dir, ec)) {
                fs::path nc_romfs = nc_dir / "romfs";
                if (fs::is_directory(nc_romfs, ec)) {
                    g_mod_roots.push_back(nc_romfs);
                    log("fs: crowd removal (legacy mod): mounted %s", nc_romfs.string().c_str());
                } else {
                    g_mod_roots.push_back(nc_dir);
                    log("fs: crowd removal (legacy mod): mounted %s", nc_dir.string().c_str());
                }
            }
        }
    }
}

bool safe_rel(const std::string& rel) {  // no ".." part: a mod path never leaves its folder
    size_t i = 0;
    while (i <= rel.size()) {
        size_t j = rel.find('/', i);
        if (j == std::string::npos) j = rel.size();
        if (rel.compare(i, j - i, "..") == 0) return false;
        i = j + 1;
    }
    return true;
}

// The host file of the highest priority mod that has `rel`, or empty.
fs::path mod_file(const std::string& rel) {
    if (g_mod_roots.empty() || rel.empty() || !safe_rel(rel)) return {};
    std::error_code ec;
    for (auto it = g_mod_roots.rbegin(); it != g_mod_roots.rend(); ++it) {
        fs::path p = *it / fs::u8path(rel);
        if (fs::is_regular_file(p, ec)) return p;
        fs::path ci = find_case_insensitive(*it, rel);
        if (!ci.empty() && fs::is_regular_file(ci, ec)) return ci;
    }
    return {};
}

constexpr uint64_t kCostumeCpkTocOffset = 0x800;
constexpr uint64_t kCostumeCpkAlignment = 0x800;

fs::path costume_cpk_path() {
    return data_root() / "costume_framework" / "CostumeFramework.cpk";
}

struct UtfValue {
    uint8_t type = 0;
    uint64_t number = 0;
    std::string text;
    std::vector<uint8_t> bytes;
};
struct UtfColumn {
    std::string name;
    uint8_t type = 0;
    uint8_t storage = 0x10; // 0x10 none, 0x30 constant, 0x50 per-row
    std::vector<UtfValue> rows;
    UtfValue constant;
};

UtfValue utf_u16(uint16_t value) { return UtfValue{0x02, value, {}, {}}; }
UtfValue utf_u32(uint32_t value) { return UtfValue{0x04, value, {}, {}}; }
UtfValue utf_u64(uint64_t value) { return UtfValue{0x06, value, {}, {}}; }
UtfValue utf_string(std::string value) { return UtfValue{0x0A, 0, std::move(value), {}}; }
UtfValue utf_data(std::vector<uint8_t> value) { return UtfValue{0x0B, 0, {}, std::move(value)}; }
UtfColumn utf_empty(std::string name, uint8_t type) {
    UtfColumn column; column.name = std::move(name); column.type = type; return column;
}
UtfColumn utf_rows(std::string name, uint8_t type, std::vector<UtfValue> values) {
    UtfColumn column; column.name = std::move(name); column.type = type;
    column.storage = 0x50; column.rows = std::move(values); return column;
}
UtfColumn utf_constant(std::string name, uint8_t type, UtfValue value) {
    UtfColumn column; column.name = std::move(name); column.type = type;
    column.storage = 0x30; column.constant = std::move(value); return column;
}
void utf_be16(std::vector<uint8_t>& out, uint16_t value) {
    out.push_back(uint8_t(value >> 8)); out.push_back(uint8_t(value));
}
void utf_be32(std::vector<uint8_t>& out, uint32_t value) {
    out.push_back(uint8_t(value >> 24)); out.push_back(uint8_t(value >> 16));
    out.push_back(uint8_t(value >> 8)); out.push_back(uint8_t(value));
}
void utf_be64(std::vector<uint8_t>& out, uint64_t value) {
    for (int shift = 56; shift >= 0; shift -= 8) out.push_back(uint8_t(value >> shift));
}
void utf_le64(std::vector<uint8_t>& out, uint64_t value) {
    for (int shift = 0; shift < 64; shift += 8) out.push_back(uint8_t(value >> shift));
}
uint64_t costume_align_up(uint64_t value, uint64_t alignment) {
    return (value + alignment - 1) / alignment * alignment;
}
bool utf_add_string(const std::string& value, std::vector<uint8_t>& strings,
                    std::map<std::string, uint32_t>& offsets) {
    if (offsets.contains(value)) return true;
    if (strings.size() > std::numeric_limits<uint32_t>::max()) return false;
    offsets.emplace(value, static_cast<uint32_t>(strings.size()));
    strings.insert(strings.end(), value.begin(), value.end());
    strings.push_back(0);
    return true;
}
size_t utf_value_size(uint8_t type) {
    switch (type) {
        case 0x02: return 2;
        case 0x04: case 0x0A: return 4;
        case 0x06: case 0x0B: return 8;
        default: return 0;
    }
}
bool utf_encode_value(std::vector<uint8_t>& out, const UtfValue& value, uint8_t type,
                      const std::map<std::string, uint32_t>& strings,
                      std::vector<uint8_t>& data) {
    if (value.type != type) return false;
    switch (type) {
        case 0x02: utf_be16(out, static_cast<uint16_t>(value.number)); return true;
        case 0x04: utf_be32(out, static_cast<uint32_t>(value.number)); return true;
        case 0x06: utf_be64(out, value.number); return true;
        case 0x0A: {
            auto it = strings.find(value.text);
            if (it == strings.end()) return false;
            utf_be32(out, it->second); return true;
        }
        case 0x0B: {
            if (data.size() > std::numeric_limits<uint32_t>::max() ||
                value.bytes.size() > std::numeric_limits<uint32_t>::max()) return false;
            utf_be32(out, static_cast<uint32_t>(data.size()));
            utf_be32(out, static_cast<uint32_t>(value.bytes.size()));
            data.insert(data.end(), value.bytes.begin(), value.bytes.end());
            return true;
        }
        default: return false;
    }
}
bool build_utf_table(const std::string& table_name, size_t row_count,
                     const std::vector<UtfColumn>& columns, std::vector<uint8_t>& result) {
    if (columns.size() > std::numeric_limits<uint16_t>::max() ||
        row_count > std::numeric_limits<uint32_t>::max()) return false;
    std::vector<uint8_t> strings, data, descriptors, row_bytes;
    std::map<std::string, uint32_t> string_offsets;
    if (!utf_add_string("<NULL>", strings, string_offsets) ||
        !utf_add_string(table_name, strings, string_offsets)) return false;
    for (const auto& column : columns) {
        if (!utf_add_string(column.name, strings, string_offsets)) return false;
        if (column.storage == 0x30 && column.type == 0x0A &&
            !utf_add_string(column.constant.text, strings, string_offsets)) return false;
        if (column.storage == 0x50) {
            if (column.rows.size() != row_count) return false;
            if (column.type == 0x0A)
                for (const auto& value : column.rows)
                    if (!utf_add_string(value.text, strings, string_offsets)) return false;
        }
    }
    for (const auto& column : columns) {
        descriptors.push_back(uint8_t(column.storage | column.type));
        utf_be32(descriptors, string_offsets[column.name]);
        if (column.storage == 0x30 &&
            !utf_encode_value(descriptors, column.constant, column.type, string_offsets, data))
            return false;
    }
    size_t row_length = 0;
    for (const auto& column : columns)
        if (column.storage == 0x50) {
            const size_t n = utf_value_size(column.type);
            if (!n || row_length > std::numeric_limits<uint16_t>::max() - n) return false;
            row_length += n;
        }
    row_bytes.reserve(row_length * row_count);
    for (size_t row = 0; row < row_count; ++row)
        for (const auto& column : columns)
            if (column.storage == 0x50 &&
                !utf_encode_value(row_bytes, column.rows[row], column.type, string_offsets, data))
                return false;

    const size_t rows_offset = 0x20 + descriptors.size();
    const size_t strings_offset = rows_offset + row_bytes.size();
    const size_t data_offset = strings_offset + strings.size();
    const size_t table_size = static_cast<size_t>(costume_align_up(data_offset + data.size(), 8));
    if (table_size < 8 || table_size - 8 > std::numeric_limits<uint32_t>::max() ||
        rows_offset < 8 || strings_offset < 8 || data_offset < 8) return false;

    result.clear();
    result.reserve(table_size);
    result.insert(result.end(), {'@','U','T','F'});
    utf_be32(result, static_cast<uint32_t>(table_size - 8));
    utf_be32(result, static_cast<uint32_t>(rows_offset - 8));
    utf_be32(result, static_cast<uint32_t>(strings_offset - 8));
    utf_be32(result, static_cast<uint32_t>(data_offset - 8));
    utf_be32(result, string_offsets[table_name]);
    utf_be16(result, static_cast<uint16_t>(columns.size()));
    utf_be16(result, static_cast<uint16_t>(row_length));
    utf_be32(result, static_cast<uint32_t>(row_count));
    result.insert(result.end(), descriptors.begin(), descriptors.end());
    result.insert(result.end(), row_bytes.begin(), row_bytes.end());
    result.insert(result.end(), strings.begin(), strings.end());
    result.insert(result.end(), data.begin(), data.end());
    result.resize(table_size, 0);
    return true;
}
std::vector<uint8_t> build_cpk_chunk(const char magic[4], const std::vector<uint8_t>& table) {
    std::vector<uint8_t> chunk;
    chunk.reserve(16 + table.size());
    chunk.insert(chunk.end(), magic, magic + 4);
    chunk.insert(chunk.end(), {0xFF, 0, 0, 0});
    utf_le64(chunk, table.size());
    chunk.insert(chunk.end(), table.begin(), table.end());
    return chunk;
}
bool normalize_cpk_virtual_path(std::string& path) {
    if (path.empty() || path.front() == '/' || path.front() == '\\') return false;
    std::string component;
    for (char& ch : path) {
        if (ch == '\\') ch = '/';
        const unsigned char raw = static_cast<unsigned char>(ch);
        if (ch == ':') return false;
        if (ch == '/') {
            if (component.empty() || component == "." || component == "..") return false;
            component.clear();
        } else {
            if (raw < 0x20) return false;
            component.push_back(ch);
        }
    }
    return !component.empty() && component != "." && component != "..";
}
struct CostumeCpkEntry {
    std::string virtual_path, dir_name, file_name;
    fs::path host_path;
    uint32_t file_size = 0, id = 0;
    uint64_t file_offset = 0;
};
bool build_costume_cpk(const std::vector<std::pair<std::string, std::string>>& input) {
    const fs::path output_path = costume_cpk_path();
    const fs::path temp_path = output_path.string() + ".tmp";
    std::error_code ec;
    std::map<std::string, CostumeCpkEntry> unique;
    for (const auto& [raw_virtual, raw_host] : input) {
        std::string virtual_path = raw_virtual;
        if (!normalize_cpk_virtual_path(virtual_path) || raw_host.empty()) continue;
        std::string key = virtual_path;
        for (char& ch : key) ch = char(std::tolower(static_cast<unsigned char>(ch)));
        fs::path host = fs::u8path(raw_host);
        if (!fs::is_regular_file(host, ec)) continue;
        const uintmax_t size = fs::file_size(host, ec);
        if (ec || size > std::numeric_limits<uint32_t>::max()) { ec.clear(); continue; }
        const size_t slash = virtual_path.find_last_of('/');
        CostumeCpkEntry entry;
        entry.virtual_path = virtual_path;
        entry.dir_name = slash == std::string::npos ? std::string{} : virtual_path.substr(0, slash);
        entry.file_name = slash == std::string::npos ? virtual_path : virtual_path.substr(slash + 1);
        entry.host_path = std::move(host);
        entry.file_size = static_cast<uint32_t>(size);
        unique.insert_or_assign(key, std::move(entry));
    }
    if (unique.empty()) {
        fs::remove(output_path, ec);
        fs::remove(temp_path, ec);
        return true;
    }
    std::vector<CostumeCpkEntry> entries;
    entries.reserve(unique.size());
    uint32_t next_id = 0;
    for (auto& [key, entry] : unique) {
        entry.id = next_id++;
        entries.push_back(std::move(entry));
    }
    auto build_toc = [&](std::vector<uint8_t>& table) {
        std::vector<UtfValue> dirs, names, sizes, extracts, offsets, ids;
        dirs.reserve(entries.size()); names.reserve(entries.size()); sizes.reserve(entries.size());
        extracts.reserve(entries.size()); offsets.reserve(entries.size()); ids.reserve(entries.size());
        for (const auto& entry : entries) {
            dirs.push_back(utf_string(entry.dir_name));
            names.push_back(utf_string(entry.file_name));
            sizes.push_back(utf_u32(entry.file_size));
            extracts.push_back(utf_u32(entry.file_size));
            offsets.push_back(utf_u64(entry.file_offset));
            ids.push_back(utf_u32(entry.id));
        }
        std::vector<UtfColumn> columns;
        columns.push_back(utf_rows("DirName", 0x0A, std::move(dirs)));
        columns.push_back(utf_rows("FileName", 0x0A, std::move(names)));
        columns.push_back(utf_rows("FileSize", 0x04, std::move(sizes)));
        columns.push_back(utf_rows("ExtractSize", 0x04, std::move(extracts)));
        columns.push_back(utf_rows("FileOffset", 0x06, std::move(offsets)));
        columns.push_back(utf_rows("ID", 0x04, std::move(ids)));
        columns.push_back(utf_constant("UserString", 0x0A, utf_string("<NULL>")));
        return build_utf_table("CpkTocInfo", entries.size(), columns, table);
    };

    std::vector<uint8_t> placeholder_toc;
    if (!build_toc(placeholder_toc)) return false;
    const uint64_t content_offset = costume_align_up(
        kCostumeCpkTocOffset + 16 + placeholder_toc.size(), kCostumeCpkAlignment);
    fs::create_directories(output_path.parent_path(), ec);
    if (ec) return false;
    fs::remove(temp_path, ec);
    ec.clear();
    std::ofstream out(temp_path, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.seekp(static_cast<std::streamoff>(content_offset));
    std::array<char, 0x800> zeros{};
    uint64_t packed_size = 0, extracted_size = 0;
    for (auto& entry : entries) {
        const std::streamoff absolute = out.tellp();
        if (absolute < 0 || uint64_t(absolute) < kCostumeCpkTocOffset) { out.close(); fs::remove(temp_path, ec); return false; }
        entry.file_offset = uint64_t(absolute) - kCostumeCpkTocOffset;
        std::ifstream source(entry.host_path, std::ios::binary);
        if (!source) { out.close(); fs::remove(temp_path, ec); return false; }
        std::array<char, 1 << 16> buffer{};
        uint64_t copied = 0;
        while (source) {
            source.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
            const std::streamsize got = source.gcount();
            if (got > 0) {
                out.write(buffer.data(), got);
                copied += static_cast<uint64_t>(got);
            }
        }
        if (!source.eof() || copied != entry.file_size || !out) {
            out.close(); fs::remove(temp_path, ec); return false;
        }
        packed_size += copied;
        extracted_size += copied;
        const std::streamoff current_pos = static_cast<std::streamoff>(out.tellp());
        if (current_pos < 0) { out.close(); fs::remove(temp_path, ec); return false; }
        const uint64_t next = costume_align_up(static_cast<uint64_t>(current_pos), kCostumeCpkAlignment);
        uint64_t pad = next - static_cast<uint64_t>(current_pos);
        while (pad) {
            const size_t chunk = static_cast<size_t>(std::min<uint64_t>(pad, zeros.size()));
            out.write(zeros.data(), static_cast<std::streamsize>(chunk));
            pad -= chunk;
        }
    }
    const std::streamoff content_end_pos = out.tellp();
    if (content_end_pos < 0) { out.close(); fs::remove(temp_path, ec); return false; }
    const uint64_t content_size = uint64_t(content_end_pos) - content_offset;

    std::vector<uint8_t> toc_table;
    if (!build_toc(toc_table)) { out.close(); fs::remove(temp_path, ec); return false; }
    const std::vector<uint8_t> toc_chunk = build_cpk_chunk("TOC ", toc_table);

    const uint64_t enabled_packed = extracted_size * 2;
    const uint64_t enabled_data = extracted_size + packed_size;
    const uint16_t align16 = static_cast<uint16_t>(kCostumeCpkAlignment);
    std::vector<UtfColumn> header_columns;
    header_columns.push_back(utf_rows("UpdateDateTime",0x06,{utf_u64(0)}));
    header_columns.push_back(utf_empty("FileSize",0x06));
    header_columns.push_back(utf_rows("ContentOffset",0x06,{utf_u64(content_offset)}));
    header_columns.push_back(utf_rows("ContentSize",0x06,{utf_u64(content_size)}));
    header_columns.push_back(utf_rows("TocOffset",0x06,{utf_u64(kCostumeCpkTocOffset)}));
    header_columns.push_back(utf_rows("TocSize",0x06,{utf_u64(toc_chunk.size())}));
    header_columns.push_back(utf_empty("TocCrc",0x04));
    header_columns.push_back(utf_empty("HtocOffset",0x06));
    header_columns.push_back(utf_empty("HtocSize",0x06));
    header_columns.push_back(utf_empty("EtocOffset",0x06));
    header_columns.push_back(utf_empty("EtocSize",0x06));
    header_columns.push_back(utf_empty("ItocOffset",0x06));
    header_columns.push_back(utf_empty("ItocSize",0x06));
    header_columns.push_back(utf_empty("ItocCrc",0x04));
    header_columns.push_back(utf_empty("GtocOffset",0x06));
    header_columns.push_back(utf_empty("GtocSize",0x06));
    header_columns.push_back(utf_empty("GtocCrc",0x04));
    header_columns.push_back(utf_empty("HgtocOffset",0x06));
    header_columns.push_back(utf_empty("HgtocSize",0x06));
    header_columns.push_back(utf_rows("EnabledPackedSize",0x06,{utf_u64(enabled_packed)}));
    header_columns.push_back(utf_rows("EnabledDataSize",0x06,{utf_u64(enabled_data)}));
    header_columns.push_back(utf_empty("TotalDataSize",0x06));
    header_columns.push_back(utf_empty("Tocs",0x04));
    header_columns.push_back(utf_rows("Files",0x04,{utf_u32(static_cast<uint32_t>(entries.size()))}));
    header_columns.push_back(utf_rows("Groups",0x04,{utf_u32(0)}));
    header_columns.push_back(utf_rows("Attrs",0x04,{utf_u32(0)}));
    header_columns.push_back(utf_empty("TotalFiles",0x04));
    header_columns.push_back(utf_empty("Directories",0x04));
    header_columns.push_back(utf_empty("Updates",0x04));
    header_columns.push_back(utf_rows("Version",0x02,{utf_u16(7)}));
    header_columns.push_back(utf_rows("Revision",0x02,{utf_u16(11)}));
    header_columns.push_back(utf_rows("Align",0x02,{utf_u16(align16)}));
    header_columns.push_back(utf_rows("Sorted",0x02,{utf_u16(0)}));
    header_columns.push_back(utf_rows("EnableFileName",0x02,{utf_u16(1)}));
    header_columns.push_back(utf_empty("EID",0x02));
    header_columns.push_back(utf_rows("CpkMode",0x04,{utf_u32(1)}));
    header_columns.push_back(utf_rows("Tvers",0x0A,{utf_string("CPKMC2.45.00, DLL3.15.00")}));
    header_columns.push_back(utf_empty("Comment",0x0A));
    header_columns.push_back(utf_rows("Codec",0x04,{utf_u32(0)}));
    header_columns.push_back(utf_rows("DpkItoc",0x04,{utf_u32(0)}));
    header_columns.push_back(utf_rows("EnableTocCrc",0x02,{utf_u16(0)}));
    header_columns.push_back(utf_rows("EnableFileCrc",0x02,{utf_u16(0)}));
    header_columns.push_back(utf_rows("CrcMode",0x04,{utf_u32(0)}));
    header_columns.push_back(utf_rows("CrcTable",0x0B,{utf_data({})}));
    std::vector<uint8_t> header_table;
    if (!build_utf_table("CpkHeader", 1, header_columns, header_table)) {
        out.close(); fs::remove(temp_path, ec); return false;
    }
    const std::vector<uint8_t> header_chunk = build_cpk_chunk("CPK ", header_table);
    if (header_chunk.size() > kCostumeCpkTocOffset - 6) {
        out.close(); fs::remove(temp_path, ec); return false;
    }
    out.seekp(0);
    out.write(reinterpret_cast<const char*>(header_chunk.data()), static_cast<std::streamsize>(header_chunk.size()));
    out.seekp(static_cast<std::streamoff>(kCostumeCpkTocOffset - 6));
    out.write("(c)CRI", 6);
    out.seekp(static_cast<std::streamoff>(kCostumeCpkTocOffset));
    out.write(reinterpret_cast<const char*>(toc_chunk.data()), static_cast<std::streamsize>(toc_chunk.size()));
    out.flush();
    const bool ok = bool(out);
    out.close();
    if (!ok) { fs::remove(temp_path, ec); return false; }
    fs::rename(temp_path, output_path, ec);
    if (ec) {
        ec.clear(); fs::remove(output_path, ec); ec.clear();
        fs::rename(temp_path, output_path, ec);
    }
    if (ec) { fs::remove(temp_path, ec); return false; }
    return true;
}

// CRI receives a normal Switch-style mount path. The HLE sd: mount maps it to the selected Android data root.
std::vector<std::string> mod_cpk_guest_paths() {
    std::lock_guard lk(g_fs);
    std::vector<std::string> paths;
    std::unordered_map<std::string, bool> seen;
    std::error_code generated_ec;
    if (fs::is_regular_file(costume_cpk_path(), generated_ec))
        paths.push_back("sd:/costume_framework/CostumeFramework.cpk");
    // CRI searches equal-priority binds in bind order: highest-priority mods must bind first.
    // The generated Costume Framework overlay is first so its PC AddBind paths win.
    for (auto it = g_mod_roots.rbegin(); it != g_mod_roots.rend(); ++it) {
        const auto& root = *it;
        fs::path cpk = find_case_insensitive(root, "CPK/PATCH1.CPK");
        if (cpk.empty()) continue;
        fs::path rel = cpk.lexically_relative(data_root());
        if (rel.empty() || rel.is_absolute()) continue;
        std::string key = utf8(rel);
        for (char& ch : key) {
            if (ch == '\\') ch = '/';
            ch = char(std::tolower(static_cast<unsigned char>(ch)));
        }
        if (!seen.emplace(key, true).second) continue;
        std::string guest = "sd:/" + utf8(rel);
        for (char& ch : guest) if (ch == '\\') ch = '/';
        paths.push_back(std::move(guest));  // highest-to-lowest priority: first bind wins.
    }
    return paths;
}

bool read_guest_c_string(uint64_t address, std::string& out) {
    if (address < kAddressSpaceBase || address >= kAddressSpaceBase + kAddressSpaceSize) return false;
    out.clear();
    for (size_t i = 0; i < 1024; ++i) {
        const uint64_t at = address + i;
        if (at >= kAddressSpaceBase + kAddressSpaceSize) return false;
        const VmInfo vm = vm_query(at);
        if (vm.state == kMemFree || vm.state == kMemInaccessible || at < vm.addr || at >= vm.addr + vm.size)
            return false;
        const char ch = *reinterpret_cast<const char*>(at);
        if (!ch) return true;
        out.push_back(ch);
    }
    return false;
}

bool is_patch_cpk_guest_path(const std::string& path) {
    std::string key = path;
    for (char& ch : key) {
        if (ch == '\\') ch = '/';
        ch = char(std::tolower(static_cast<unsigned char>(ch)));
    }
    return key == "cpk/patch1.cpk" || key.ends_with("/cpk/patch1.cpk");
}

// CRI's native binder accepts multiple independent CPK sources. Preserve the game's
// own bind, then bind the generated Costume Framework loose-asset overlay first,
// followed by regular mod archives in LayeredFS priority order. Source mods remain
// untouched; only the generated overlay is packed once during mod scanning.
void cpk_bind_hook(CPU& c) {
    const uint64_t binder = c.x[0];
    std::string source_path;
    const bool is_patch = read_guest_c_string(c.x[1], source_path) && is_patch_cpk_guest_path(source_path);
    if (is_patch) {
        g_multi_cpk_active.store(true, std::memory_order_release);
        log("fs: CRI PATCH1 bind observed: %s", source_path.c_str());
    }

    call(c, g_original_cpk_bind);
    const uint64_t original_result = c.x[0];
    if (!is_patch || int32_t(original_result) != 1) return;

    {
        std::lock_guard lk(g_cpk_bind_lock);
        if (!g_cpk_bound_binders.emplace(binder, true).second) {
            c.x[0] = original_result;
            return;
        }
    }

    const std::vector<std::string> paths = mod_cpk_guest_paths();
    // With no game PATCH1.CPK, HLE opens the generated overlay first when present;
    // otherwise it opens the highest-priority mod archive. Skip that exact seed.
    // Remaining archives stay highest-to-lowest, so first-bind-wins keeps priority.
    std::string seed_guest;
    if (!game_patch_cpk_exists()) {
        std::error_code ec;
        if (fs::is_regular_file(costume_cpk_path(), ec)) {
            seed_guest = "sd:/costume_framework/CostumeFramework.cpk";
        } else {
            const fs::path seed = mod_file("cpk/patch1.cpk");
            if (!seed.empty()) {
                const fs::path rel = seed.lexically_relative(data_root());
                if (!rel.empty() && !rel.is_absolute()) seed_guest = "sd:/" + utf8(rel);
            }
        }
        for (char& ch : seed_guest) if (ch == '\\') ch = '/';
    }
    size_t guest_bytes = 0;
    for (const auto& path : paths) if (path != seed_guest) guest_bytes += path.size() + 1;
    if (guest_bytes) {
        // Guest CRI code cannot dereference std::string::c_str() from the host heap. Copy all paths into guest memory.
        const uint64_t guest_buffer = kernel_alloc(guest_bytes, 8);
        size_t offset = 0;
        for (const auto& path : paths) {
            if (path == seed_guest) continue;
            const size_t length = path.size() + 1;
            const uint64_t guest_path = guest_buffer + offset;
            std::memcpy(reinterpret_cast<void*>(guest_path), path.c_str(), length);
            c.x[0] = binder;
            c.x[1] = guest_path;
            call(c, g_original_cpk_bind);
            const int result = int32_t(c.x[0]);
            log("fs: CRI mod CPK bind %s -> %d", path.c_str(), result);
            if (result != 1) log("fs: CRI mod CPK skipped after bind failure: %s", path.c_str());
            offset += length;
        }
    }
    c.x[0] = original_result;
}

void install_multi_cpk_hook() {
    if (g_cpk_hook_attempted) return;
    g_cpk_hook_attempted = true;
    const LoadedModule* main = module_at(find_symbol("nnMain"));
    if (!main) {
        log("fs: multi-CPK disabled: main module was not found");
        return;
    }
    // CRIWARE CPK binder entry used by P5R and the p5rcbt multi-CPK binder.
    g_original_cpk_bind = hook_function(main->base + 0x8a92e0, cpk_bind_hook);
    if (!g_original_cpk_bind) {
        log("fs: multi-CPK disabled: CRI binder hook at main+0x8a92e0 could not be installed");
        return;
    }
    log("fs: multi-CPK hook installed; waiting for the game's PATCH1.CPK bind");
}

bool mod_has_dir(const std::string& rel) {
    if (g_mod_roots.empty() || !safe_rel(rel)) return false;
    std::error_code ec;
    for (auto& r : g_mod_roots) {
        if (fs::is_directory(rel.empty() ? r : r / fs::u8path(rel), ec)) return true;
        if (!rel.empty()) {
            fs::path ci = find_case_insensitive(r, rel);
            if (!ci.empty() && fs::is_directory(ci, ec)) return true;
        }
    }
    return false;
}

// ---- mounts ---------------------------------------------------------------------------------------------------

void QueryMountRomCacheSize(CPU& c) {
    st<uint64_t>(c.x[0], 0x1000);
    c.x[0] = kOk;
}

void MountRom(CPU& c) {
    std::unique_lock lk(g_fs);
    std::string name = cstr(c.x[0]);
    scan_mods();
    if (!g_mounts.count("sd")) mount("sd", data_root());
    install_multi_cpk_hook();
    if (game_image()) {
        g_mounts[name] = data_root() / "extract" / "romfs";
        g_image_mounts[name] = true;
        log("fs: mounted %s: -> the game file's RomFS", name.c_str());
    } else {
        mount(name, data_root() / "extract" / "romfs");
    }
    c.x[0] = kOk;
    const auto roots = g_mod_roots;
    const auto callback = g_mod_roots_callback;
    lk.unlock();
    if (callback) callback(roots);
}

// The save folder of the account::Uid at a guest address: user/save for the first user, user/save_<uid> for the others.
fs::path save_dir_of(uint64_t uid_addr) {
    uint64_t lo = ld<uint64_t>(uid_addr), hi = ld<uint64_t>(uid_addr + 8);
    user_opened(lo, hi);
    return data_root() / "user" / user_save_dir(lo, hi);
}

void EnsureSaveData(CPU& c) {
    std::error_code ec;
    fs::path p = save_dir_of(c.x[0]);
    fs::create_directories(p, ec);
    log("fs: EnsureSaveData -> %s", p.string().c_str());
    c.x[0] = kOk;
}

void MountSaveData(CPU& c) {
    std::lock_guard lk(g_fs);
    std::string name = cstr(c.x[0]);
    mount(name, save_dir_of(c.x[1]));
    c.x[0] = kOk;
}

void Unmount(CPU& c) {
    std::lock_guard lk(g_fs);
    g_mounts.erase(cstr(c.x[0]));
    g_image_mounts.erase(cstr(c.x[0]));
    c.x[0] = kOk;
}

void Commit(CPU& c) { c.x[0] = kOk; }
void EnableGlobalFileDataCache(CPU& c) { c.x[0] = kOk; }
void DisableGlobalFileDataCache(CPU& c) { c.x[0] = kOk; }

// ---- files ----------------------------------------------------------------------------------------------------

void CreateFile(CPU& c) {
    std::lock_guard lk(g_fs);
    fs::path p = resolve(cstr(c.x[0]));
    int64_t size = int64_t(c.x[1]);
    if (p.empty() || !fs::exists(p.parent_path())) {
        c.x[0] = kPathNotFound;
        return;
    }
    if (fs::exists(p)) {
        c.x[0] = kPathAlreadyExists;
        return;
    }
    FILE* f = plat::fopen_utf8(utf8(p), "wb");
    if (f) {
        if (size > 0) {
            plat::fseek64(f, size - 1, SEEK_SET);
            fputc(0, f);
        }
        fclose(f);
    }
    c.x[0] = f ? kOk : kPathNotFound;
}

void DeleteFile(CPU& c) {
    std::lock_guard lk(g_fs);
    fs::path p = resolve(cstr(c.x[0]));
    std::error_code ec;
    c.x[0] = !p.empty() && fs::remove(p, ec) ? kOk : kPathNotFound;
}

void CreateDirectory(CPU& c) {
    std::lock_guard lk(g_fs);
    fs::path p = resolve(cstr(c.x[0]));
    if (p.empty()) {
        c.x[0] = kPathNotFound;
        return;
    }
    if (fs::exists(p)) {
        c.x[0] = kPathAlreadyExists;
        return;
    }
    std::error_code ec;
    c.x[0] = fs::create_directory(p, ec) ? kOk : kPathNotFound;
}

void GetEntryType(CPU& c) {  // (DirectoryEntryType* out, path)
    std::lock_guard lk(g_fs);
    std::string guest = cstr(c.x[1]);
    fs::path p = resolve(guest);
    if (find_virtual(p) || find_virtual_str(guest)) {
        st<uint32_t>(c.x[0], 1);
        c.x[0] = kOk;
        return;
    }
    if (std::string rel; image_rel(guest, rel)) {
        if (g_multi_cpk_active.load(std::memory_order_acquire) && is_patch_cpk_rel(rel)) {
            const nxi::GameImage* image = game_image();
            const nxi::GameImage::Entry* patch = image ? image->find(rel) : nullptr;
            bool patch_exists = patch && !patch->dir;
            if (!patch_exists) {
                const fs::path extracted = find_case_insensitive(
                    data_root() / "extract" / "romfs", rel);
                std::error_code ec;
                patch_exists = !extracted.empty() && fs::is_regular_file(extracted, ec);
                if (!patch_exists) patch_exists = !mod_file(rel).empty();
                if (!patch_exists) patch_exists = fs::is_regular_file(costume_cpk_path(), ec);
            }
            if (patch_exists) {
                st<uint32_t>(c.x[0], 1);
                c.x[0] = kOk;
                return;
            }
        } else if (find_virtual_str(rel) || !mod_file(rel).empty()) {
            st<uint32_t>(c.x[0], 1);
            c.x[0] = kOk;
            return;
        }
        const nxi::GameImage::Entry* e = game_image()->find(rel);
        if (e) st<uint32_t>(c.x[0], e->dir ? 0 : 1);
        else if (mod_has_dir(rel)) st<uint32_t>(c.x[0], 0), e = &kModDir;
        c.x[0] = e ? kOk : kPathNotFound;
        return;
    }
    std::error_code ec;
    if (p.empty() || !fs::exists(p, ec)) {
        c.x[0] = kPathNotFound;
        return;
    }
    st<uint32_t>(c.x[0], fs::is_directory(p) ? 0 : 1);
    c.x[0] = kOk;
}

void OpenFile(CPU& c) {  // (FileHandle* out, path, int mode: 1 read, 2 write, 4 append)
    std::lock_guard lk(g_fs);
    std::string guest = cstr(c.x[1]);
    fs::path p = resolve(guest);
    int mode = int(c.x[2]);
    const std::string* v = find_virtual(p);
    if (!v) v = find_virtual_str(guest);
    if (!v) {
        if (std::string rel; image_rel(guest, rel)) {
            v = find_virtual_str(rel);
        }
    }
    if (v) {  // served directly from memory (no std::tmpfile on Android)
        uint64_t h = g_next++;
        g_files[h] = std::make_shared<File>(v, guest);
        st<uint64_t>(c.x[0], h);
        note_open("OpenFile", guest, "virtual");
        if (trace_fs()) log("fs: OpenFile(%s) -> virtual, %zu bytes", guest.c_str(), v->size());
        c.x[0] = kOk;
        return;
    }
    if (std::string rel; image_rel(guest, rel)) {  // the game image's RomFS: read only
        // P5R Costume Framework AddBind replacements are opened as ordinary File handles.
        // GetFileSize, positional ReadFile/ReadFileOut and CloseFile therefore retain the
        // runtime's existing lifetime and I/O semantics; no parallel CRI handle is needed.
        // This is limited to read-only RomFS opens; misses retain generic LayeredFS lookup.
        if (mode == 1 && g_mod_file_resolver) {
            const std::optional<fs::path> replacement = g_mod_file_resolver(rel);
            std::error_code replacement_ec;
            if (replacement && fs::is_regular_file(*replacement, replacement_ec)) {
                if (FILE* f = plat::fopen_utf8(utf8(*replacement), "rb")) {
                    auto fp = std::make_shared<File>(f, guest);
                    uint64_t h = g_next++;
                    g_files[h] = std::move(fp);
                    st<uint64_t>(c.x[0], h);
                    note_open("OpenFile", guest, "ok (framework loose file)");
                    if (trace_fs()) log("fs: OpenFile(%s) -> framework loose file", guest.c_str());
                    c.x[0] = kOk;
                    return;
                }
            }
        }
        fs::path mod_path;
        if (g_multi_cpk_active.load(std::memory_order_acquire) && is_patch_cpk_rel(rel)) {
            const nxi::GameImage* image = game_image();
            const nxi::GameImage::Entry* original = image ? image->find(rel) : nullptr;
            if (!original || original->dir) {
                if (game_patch_cpk_exists()) {
                    const fs::path extracted = find_case_insensitive(
                        data_root() / "extract" / "romfs", rel);
                    std::error_code extracted_ec;
                    if (!extracted.empty() && fs::is_regular_file(extracted, extracted_ec))
                        mod_path = extracted;
                } else {
                    const fs::path generated = costume_cpk_path();
                    std::error_code generated_ec;
                    if (fs::is_regular_file(generated, generated_ec))
                        mod_path = generated;
                    else
                        mod_path = mod_file(rel);
                }
            }
        } else {
            mod_path = mod_file(rel);
        }
        if (!mod_path.empty()) {  // a mod's file replaces (or adds to) the game's
            if (FILE* f = plat::fopen_utf8(utf8(mod_path), "rb")) {
                auto fp = std::make_shared<File>(f, guest);
                attach_cpk_crowd_patch(*fp);
                uint64_t h = g_next++;
                g_files[h] = std::move(fp);
                st<uint64_t>(c.x[0], h);
                note_open("OpenFile", guest, "ok (mod)");
                log("fs: mod file %s", rel.c_str());
                c.x[0] = kOk;
                return;
            }
        }
        const nxi::GameImage::Entry* e = game_image()->find(rel);
        if (!e || e->dir) {
            note_open("OpenFile", guest, "not in the game file");
            if (trace_fs()) log("fs: OpenFile(%s) not found in the game file", guest.c_str());
            c.x[0] = kPathNotFound;
            return;
        }
        auto fp = std::make_shared<File>(e, guest);
        attach_cpk_crowd_patch(*fp);
        uint64_t h = g_next++;
        g_files[h] = std::move(fp);
        st<uint64_t>(c.x[0], h);
        note_open("OpenFile", guest, "ok (game file)");
        if (trace_fs()) log("fs: OpenFile(%s, %d) -> %llu (game file)", guest.c_str(), mode, (unsigned long long)h);
        c.x[0] = kOk;
        return;
    }
    std::error_code ec;
    if (p.empty() || !fs::is_regular_file(p, ec)) {
        note_open("OpenFile", guest, p.empty() ? "unknown mount" : "not found");
        if (trace_fs()) log("fs: OpenFile(%s) not found", guest.c_str());
        c.x[0] = kPathNotFound;
        return;
    }
    FILE* f = plat::fopen_utf8(utf8(p), (mode & 2) ? "r+b" : "rb");
    if (!f) {
        note_open("OpenFile", guest, "the host could not open it");
        if (trace_fs()) log("fs: OpenFile(%s) failed to open on the host (errno %d)", guest.c_str(), errno);
        c.x[0] = kPathNotFound;
        return;
    }
    auto fp = std::make_shared<File>(f, guest);
    if (!(mode & 2)) attach_cpk_crowd_patch(*fp);
    uint64_t h = g_next++;
    g_files[h] = std::move(fp);
    st<uint64_t>(c.x[0], h);
    note_open("OpenFile", guest, "ok");
    if (trace_fs()) log("fs: OpenFile(%s, %d) -> %llu", guest.c_str(), mode, (unsigned long long)h);
    c.x[0] = kOk;
}

std::shared_ptr<File> open_file(uint64_t h) {
    std::lock_guard lk(g_fs);
    auto it = g_files.find(h);
    return it == g_files.end() ? nullptr : it->second;
}

void CloseFile(CPU& c) {
    std::lock_guard lk(g_fs);
    g_files.erase(c.x[0]);
}

void GetFileSize(CPU& c) {  // (s64* out, FileHandle)
    auto file = open_file(c.x[1]);
    if (!file) {
        c.x[0] = kTargetNotFound;
        return;
    }
    if (file->virt) {
        st<int64_t>(c.x[0], int64_t(file->virt->size()));
        c.x[0] = kOk;
        return;
    }
    if (file->cpk_patch && file->cpk_patch->virtual_size > 0) {
        st<int64_t>(c.x[0], int64_t(file->cpk_patch->virtual_size));
        c.x[0] = kOk;
        return;
    }
    if (file->entry) {
        st<int64_t>(c.x[0], int64_t(file->entry->size));
        c.x[0] = kOk;
        return;
    }
    std::lock_guard lk(g_fs);  // the FILE position is shared with writers
    FILE* f = file->f;
    int64_t cur = plat::ftell64(f);
    plat::fseek64(f, 0, SEEK_END);
    st<int64_t>(c.x[0], plat::ftell64(f));
    if (g_trace) log("fs: size %s = %lld", file->path.c_str(), (long long)ld<int64_t>(c.x[0]));
    plat::fseek64(f, cur, SEEK_SET);
    c.x[0] = kOk;
}

uint64_t read_at(const File& file, int64_t off, uint64_t buf, uint64_t size) {
    if (file.virt) {
        if (off < 0 || uint64_t(off) >= file.virt->size()) return 0;
        uint64_t avail = file.virt->size() - uint64_t(off);
        uint64_t n = std::min(size, avail);
        if (n) std::memcpy(reinterpret_cast<void*>(buf), file.virt->data() + off, size_t(n));
        return n;
    }
    uint64_t t0 = plat::monotonic_ns();
    uint64_t n = 0;
    if (file.cpk_patch && file.cpk_patch->virtual_size > 0) {
        if (off < 0 || uint64_t(off) >= file.cpk_patch->virtual_size) return 0;
        const uint64_t req = std::min<uint64_t>(size, file.cpk_patch->virtual_size - uint64_t(off));
        uint8_t* dst = reinterpret_cast<uint8_t*>(buf);
        if (uint64_t(off) < file.cpk_patch->orig_size) {
            const uint64_t base_req = std::min<uint64_t>(req, file.cpk_patch->orig_size - uint64_t(off));
            n = file.entry ? game_image()->read(*file.entry, uint64_t(off), dst, base_req)
                           : plat::read_at(file.f, off, dst, base_req);
            if (n < base_req) return n;
        }
        if (req > n) {
            std::memset(dst + n, 0, size_t(req - n));
            n = req;
        }
    } else {
        n = file.entry ? game_image()->read(*file.entry, uint64_t(off), reinterpret_cast<void*>(buf), size)
                       : plat::read_at(file.f, off, reinterpret_cast<void*>(buf), size);
    }
    if (file.cpk_patch && n > 0 && off >= 0) {
        uint8_t* dst = reinterpret_cast<uint8_t*>(buf);
        const uint64_t rd_lo = uint64_t(off);
        const uint64_t rd_hi = rd_lo + n;
        for (const CpkOverlay& ov : file.cpk_patch->overlays) {
            const uint64_t ov_lo = ov.offset;
            const uint64_t ov_hi = ov.offset + ov.data.size();
            if (rd_hi > ov_lo && rd_lo < ov_hi) {
                const uint64_t lo = std::max(rd_lo, ov_lo);
                const uint64_t hi = std::min(rd_hi, ov_hi);
                std::memcpy(dst + (lo - rd_lo), ov.data.data() + (lo - ov_lo), size_t(hi - lo));
            }
        }
    }
    uint64_t ms = (plat::monotonic_ns() - t0) / 1'000'000;
    if (g_trace) log("fs: read %s at %lld size %llu -> %llu", file.path.c_str(), (long long)off, (unsigned long long)size,
                     (unsigned long long)n);
    if (trace_fs() && file.path.find(".bwav") != std::string::npos) {  // streamed audio: is it being consumed?
        static std::mutex m;
        static std::map<std::string, uint64_t> reads;
        std::lock_guard lk(m);
        uint64_t k = ++reads[file.path];
        if (k <= 3 || k % 50 == 0) log("fs: stream read #%llu %s at %lld", (unsigned long long)k, file.path.c_str(), (long long)off);
    }
    if (ms >= 30)
        log("fs: slow read %s: %llu bytes at %lld took %llu ms", file.path.c_str(), (unsigned long long)size,
            (long long)off, (unsigned long long)ms);
    return n;
}

void ReadFileOut(CPU& c) {  // (size_t* out, FileHandle, s64 off, void* buf, size_t size)
    auto file = open_file(c.x[1]);
    if (!file) {
        c.x[0] = kTargetNotFound;
        return;
    }
    st<uint64_t>(c.x[0], read_at(*file, int64_t(c.x[2]), c.x[3], c.x[4]));
    c.x[0] = kOk;
}

void ReadFile(CPU& c) {  // (FileHandle, s64 off, void* buf, size_t size)
    auto file = open_file(c.x[0]);
    if (!file) {
        c.x[0] = kTargetNotFound;
        return;
    }
    read_at(*file, int64_t(c.x[1]), c.x[2], c.x[3]);
    c.x[0] = kOk;
}

void WriteFile(CPU& c) {  // (FileHandle, s64 off, const void* buf, size_t size, const WriteOption&)
    auto file = open_file(c.x[0]);
    if (!file || !file->f) {  // the game image is read only
        c.x[0] = kTargetNotFound;
        return;
    }
    std::lock_guard lk(g_fs);
    plat::fseek64(file->f, int64_t(c.x[1]), SEEK_SET);
    fwrite(reinterpret_cast<const void*>(c.x[2]), 1, c.x[3], file->f);
    fflush(file->f);  // positional reads bypass the FILE buffer (saves only: rare and small)
    c.x[0] = kOk;
}

void FlushFile(CPU& c) {
    if (auto file = open_file(c.x[0]); file && file->f) {
        std::lock_guard lk(g_fs);
        fflush(file->f);
    }
    c.x[0] = kOk;
}

// ---- directories ----------------------------------------------------------------------------------------------

void OpenDirectory(CPU& c) {  // (DirectoryHandle* out, path, int mode: 1 dirs, 2 files)
    std::lock_guard lk(g_fs);
    fs::path p = resolve(cstr(c.x[1]));
    int mode = int(c.x[2]);
    if (std::string rel; image_rel(cstr(c.x[1]), rel)) {
        const nxi::GameImage::Entry* e = game_image()->find(rel);
        bool in_game = e && e->dir, in_mod = mod_has_dir(rel);
        note_open("OpenDirectory", cstr(c.x[1]), in_game || in_mod ? "ok (game file)" : "not in the game file");
        if (!in_game && !in_mod) {
            c.x[0] = kPathNotFound;
            return;
        }
        Dir d;
        d.from_image = true;
        // The game's folder merged with the same folder of each mod (a mod's file wins; new names are added).
        std::vector<std::pair<std::string, nxi::GameImage::Entry>> all;
        std::unordered_map<std::string, size_t> at;
        if (in_game) all = game_image()->list(rel);
        for (size_t i = 0; i < all.size(); i++) at[all[i].first] = i;
        std::error_code ec;
        for (auto& root : g_mod_roots) {
            fs::path dir = rel.empty() ? root : root / fs::u8path(rel);
            if (!safe_rel(rel) || !fs::is_directory(dir, ec)) continue;
            for (auto& me : fs::directory_iterator(dir, ec)) {
                auto u8 = me.path().filename().u8string();
                std::string name(u8.begin(), u8.end());
                nxi::GameImage::Entry en;
                en.dir = me.is_directory(ec);
                en.size = en.dir ? 0 : uint64_t(me.file_size(ec));
                if (auto f = at.find(name); f != at.end()) {
                    if (!(all[f->second].second.dir && en.dir)) all[f->second].second = en;  // dir + dir: keep
                } else {
                    at[name] = all.size();
                    all.emplace_back(name, en);
                }
            }
        }
        for (auto& kid : all)
            if ((kid.second.dir && (mode & 1)) || (!kid.second.dir && (mode & 2))) d.image.push_back(kid);
        uint64_t h = g_next++;
        g_dirs[h] = std::move(d);
        st<uint64_t>(c.x[0], h);
        c.x[0] = kOk;
        return;
    }
    std::error_code ec;
    bool found = !p.empty() && fs::is_directory(p, ec);
    note_open("OpenDirectory", cstr(c.x[1]), found ? "ok" : "not found");
    if (trace_fs()) log("fs: OpenDirectory(%s, %d)%s", cstr(c.x[1]).c_str(), mode, found ? "" : " not found");
    if (!found) {
        c.x[0] = kPathNotFound;
        return;
    }
    Dir d;
    for (auto& e : fs::directory_iterator(p, ec)) {
        bool dir = e.is_directory();
        if ((dir && (mode & 1)) || (!dir && (mode & 2))) d.entries.push_back(e);
    }
    uint64_t h = g_next++;
    g_dirs[h] = std::move(d);
    st<uint64_t>(c.x[0], h);
    c.x[0] = kOk;
}

void ReadDirectory(CPU& c) {  // (s64* out_count, DirectoryEntry* entries, DirectoryHandle, s64 max)
    std::lock_guard lk(g_fs);
    auto it = g_dirs.find(c.x[2]);
    if (it == g_dirs.end()) {
        c.x[0] = kTargetNotFound;
        return;
    }
    Dir& d = it->second;
    int64_t n = 0, max = int64_t(c.x[3]);
    for (; d.from_image && n < max && d.pos < d.image.size(); n++, d.pos++) {
        const auto& [name, e] = d.image[d.pos];
        uint64_t out = c.x[1] + uint64_t(n) * 0x310;
        std::memset(reinterpret_cast<void*>(out), 0, 0x310);
        std::memcpy(reinterpret_cast<void*>(out), name.c_str(), std::min<size_t>(name.size(), 0x300));
        st<int8_t>(out + 0x304, e.dir ? 0 : 1);
        st<int64_t>(out + 0x308, e.dir ? 0 : int64_t(e.size));
    }
    for (; !d.from_image && n < max && d.pos < d.entries.size(); n++, d.pos++) {
        const auto& e = d.entries[d.pos];
        uint64_t out = c.x[1] + uint64_t(n) * 0x310;
        std::memset(reinterpret_cast<void*>(out), 0, 0x310);
        auto u8 = e.path().filename().u8string();
        std::string name(u8.begin(), u8.end());
        std::memcpy(reinterpret_cast<void*>(out), name.c_str(), std::min<size_t>(name.size(), 0x300));
        bool dir = e.is_directory();
        st<int8_t>(out + 0x304, dir ? 0 : 1);
        st<int64_t>(out + 0x308, dir ? 0 : int64_t(e.file_size()));
    }
    st<int64_t>(c.x[0], n);
    c.x[0] = kOk;
}

void GetDirectoryEntryCount(CPU& c) {  // (s64* out, DirectoryHandle)
    std::lock_guard lk(g_fs);
    auto it = g_dirs.find(c.x[1]);
    st<int64_t>(c.x[0], it == g_dirs.end() ? 0 : int64_t(it->second.count()));
    c.x[0] = kOk;
}

void CloseDirectory(CPU& c) {
    std::lock_guard lk(g_fs);
    g_dirs.erase(c.x[0]);
}

// ---- cache storage --------------------------------------------------------------------------------------------

void OpenCacheStorageList(CPU& c) {
    st<uint64_t>(c.x[0], 1);
    c.x[0] = kOk;
}
void ReadCacheStorageList(CPU& c) {  // (int* out, CacheStorageInfo*, handle, int)
    st<int32_t>(c.x[0], 0);
    c.x[0] = kOk;
}
void CloseCacheStorageList(CPU& c) {}
void CreateCacheStorage(CPU& c) { c.x[0] = kOk; }
void DeleteCacheStorage(CPU& c) { c.x[0] = kOk; }
void MountCacheStorage(CPU& c) {  // (name, int index)
    std::lock_guard lk(g_fs);
    mount(cstr(c.x[0]), data_root() / "user" / ("cache" + std::to_string(int(c.x[1]))));
    c.x[0] = kOk;
}

// ---- SDK 16 additions (Super Mario Bros. Wonder) ---------------------------------------------------------------
// MountRom(name) without a cache buffer, and ReadFile(size_t* out, FileHandle, s64, void*, size_t, const ReadOption&)
// are the older calls with one argument less / more: the same functions serve them.

void IsSaveDataExisting(CPU& c) { c.x[0] = 1; }  // (const account::Uid&) -> bool: EnsureSaveData made it

void SetFileSize(CPU& c) {  // (FileHandle, s64 size)
    auto file = open_file(c.x[0]);
    if (!file) {
        c.x[0] = kTargetNotFound;
        return;
    }
    std::lock_guard lk(g_fs);
    if (!file->f) {  // the game image is read only
        c.x[0] = kTargetNotFound;
        return;
    }
    std::fflush(file->f);
#if defined(_WIN32)
    bool ok = _chsize_s(_fileno(file->f), int64_t(c.x[1])) == 0;
#else
    bool ok = ftruncate(fileno(file->f), off_t(c.x[1])) == 0;
#endif
    c.x[0] = ok ? kOk : kPathNotFound;
}

void DeleteDirectoryRecursively(CPU& c) {
    std::lock_guard lk(g_fs);
    fs::path p = resolve(cstr(c.x[0]));
    std::error_code ec;
    if (p.empty() || !fs::is_directory(p, ec)) {
        c.x[0] = kPathNotFound;
        return;
    }
    fs::remove_all(p, ec);
    c.x[0] = ec ? kPathNotFound : kOk;
}

}  // namespace

void set_mod_roots_callback(ModRootsCallback callback) {
    std::vector<fs::path> roots;
    ModRootsCallback installed;
    {
        std::lock_guard lk(g_fs);
        g_mod_roots_callback = std::move(callback);
        installed = g_mod_roots_callback;
        roots = g_mod_roots;
    }
    // The game can register after the first RomFS mount. Publish the already-scanned
    // roots immediately as well as forwarding all subsequent mount/scan updates.
    if (installed) installed(roots);
}

void set_mod_file_resolver(ModFileResolver resolver) {
    std::lock_guard lk(g_fs);
    g_mod_file_resolver = std::move(resolver);
}

NX_HLE("_ZN2nn2fs22QueryMountRomCacheSizeEPm", QueryMountRomCacheSize);
NX_HLE("_ZN2nn2fs8MountRomEPKcPvm", MountRom);
NX_HLE("_ZN2nn2fs14EnsureSaveDataERKNS_7account3UidE", EnsureSaveData);
NX_HLE("_ZN2nn2fs13MountSaveDataEPKcRKNS_7account3UidE", MountSaveData);
NX_HLE("_ZN2nn2fs7UnmountEPKc", Unmount);
NX_HLE("_ZN2nn2fs10DeleteFileEPKc", DeleteFile);
NX_HLE("_ZN2nn2fs10CreateFileEPKcl", CreateFile);
NX_HLE("_ZN2nn2fs8OpenFileEPNS0_10FileHandleEPKci", OpenFile);
NX_HLE("_ZN2nn2fs11GetFileSizeEPlNS0_10FileHandleE", GetFileSize);
NX_HLE("_ZN2nn2fs15CreateDirectoryEPKc", CreateDirectory);
NX_HLE("_ZN2nn2fs12GetEntryTypeEPNS0_18DirectoryEntryTypeEPKc", GetEntryType);
NX_HLE("_ZN2nn2fs9CloseFileENS0_10FileHandleE", CloseFile);
NX_HLE("_ZN2nn2fs8ReadFileEPmNS0_10FileHandleElPvm", ReadFileOut);
NX_HLE("_ZN2nn2fs8ReadFileENS0_10FileHandleElPvm", ReadFile);
NX_HLE("_ZN2nn2fs9WriteFileENS0_10FileHandleElPKvmRKNS0_11WriteOptionE", WriteFile);
NX_HLE("_ZN2nn2fs9FlushFileENS0_10FileHandleE", FlushFile);
NX_HLE("_ZN2nn2fs25EnableGlobalFileDataCacheEPvm", EnableGlobalFileDataCache);
NX_HLE("_ZN2nn2fs26DisableGlobalFileDataCacheEv", DisableGlobalFileDataCache);
NX_HLE("_ZN2nn2fs6CommitEPKc", Commit);
NX_HLE("_ZN2nn2fs13OpenDirectoryEPNS0_15DirectoryHandleEPKci", OpenDirectory);
NX_HLE("_ZN2nn2fs13ReadDirectoryEPlPNS0_14DirectoryEntryENS0_15DirectoryHandleEl", ReadDirectory);
NX_HLE("_ZN2nn2fs14CloseDirectoryENS0_15DirectoryHandleE", CloseDirectory);
NX_HLE("_ZN2nn2fs22GetDirectoryEntryCountEPlNS0_15DirectoryHandleE", GetDirectoryEntryCount);
NX_HLE("_ZN2nn2fs20OpenCacheStorageListEPNS0_22CacheStorageListHandleE", OpenCacheStorageList);
NX_HLE("_ZN2nn2fs20ReadCacheStorageListEPiPNS0_16CacheStorageInfoENS0_22CacheStorageListHandleEi", ReadCacheStorageList);
NX_HLE("_ZN2nn2fs21CloseCacheStorageListENS0_22CacheStorageListHandleE", CloseCacheStorageList);
NX_HLE("_ZN2nn2fs18CreateCacheStorageEill", CreateCacheStorage);
NX_HLE("_ZN2nn2fs18DeleteCacheStorageEi", DeleteCacheStorage);
NX_HLE("_ZN2nn2fs17MountCacheStorageEPKci", MountCacheStorage);
NX_HLE("_ZN2nn2fs8MountRomEPKc", MountRom);
NX_HLE("_ZN2nn2fs8ReadFileEPmNS0_10FileHandleElPvmRKNS0_10ReadOptionE", ReadFileOut);
NX_HLE("_ZN2nn2fs18IsSaveDataExistingERKNS_7account3UidE", IsSaveDataExisting);
NX_HLE("_ZN2nn2fs11SetFileSizeENS0_10FileHandleEl", SetFileSize);
NX_HLE("_ZN2nn2fs26DeleteDirectoryRecursivelyEPKc", DeleteDirectoryRecursively);

void log_recent_files() {
    std::unique_lock lk(g_recent_lock, std::try_to_lock);
    if (!lk.owns_lock()) return;
    log("  last file opens (newest last; thread = host thread id):");
    for (uint64_t k = 0; k < kRecentOps; k++) {
        const RecentOp& r = g_recent[(g_recent_seq + k) % kRecentOps];
        if (r.seq) log("    #%llu thread %lld  %s", (unsigned long long)r.seq, (long long)r.thread, r.text);
    }
}

bool set_costume_framework_cpk_entries(
    const std::vector<std::pair<std::string, std::string>>& entries) {
    return build_costume_cpk(entries);
}

void add_virtual_file(const std::string& path, std::string data) {
    std::lock_guard lk(g_fs);
    g_virtual[virtual_key(fs::u8path(path))] = std::move(data);
}

std::string read_game_file(const std::string& relative_to_romfs) {
    {
        std::lock_guard lk(g_fs);
        if (fs::path mp = mod_file(game_image_path(relative_to_romfs)); !mp.empty()) {
            if (FILE* f = plat::fopen_utf8(utf8(mp), "rb")) {
                std::string s;
                char buf[65536];
                size_t n;
                while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) s.append(buf, n);
                std::fclose(f);
                return s;
            }
        }
    }
    if (const nxi::GameImage* img = game_image()) {
        const nxi::GameImage::Entry* e = img->find(game_image_path(relative_to_romfs));
        if (!e || e->dir) return {};
        std::string s(size_t(e->size), '\0');
        s.resize(size_t(img->read(*e, 0, s.data(), e->size)));
        return s;
    }
    FILE* f = plat::fopen_utf8(utf8(data_root() / "extract" / "romfs" / fs::u8path(relative_to_romfs)), "rb");
    if (!f) return {};
    std::string s;
    char buf[65536];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) s.append(buf, n);
    std::fclose(f);
    return s;
}

}  // namespace nx