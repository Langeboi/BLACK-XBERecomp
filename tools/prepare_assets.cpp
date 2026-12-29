// Readies assets for a build, which needs the USA default.xbe as a file: a disc image alone is extracted beside itself,
// and the Europe default.xbe is turned into the USA one, the original kept as default.europe.xbe.
// prepare_assets <assets folder> <europe.patch>      build.bat runs it
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/common/europe_patch.h"

namespace fs = std::filesystem;
using Bytes = std::vector<uint8_t>;

namespace {

constexpr uint32_t kTitle = 0x45410083;

char Lower(char c) { return char(std::tolower(uint8_t(c))); }
uint32_t Read32(const uint8_t* at) { return at[0] | at[1] << 8 | at[2] << 16 | uint32_t(at[3]) << 24; }
uint32_t Read16(const uint8_t* at) { return uint32_t(at[0] | at[1] << 8); }

// UTF-8, where path::string throws for what the code page lacks
std::string Text(const fs::path& path) {
    std::u8string s = path.u8string();
    return {s.begin(), s.end()};
}

std::string Sha1(Bytes data) {
    uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
    auto rol = [](uint32_t v, int n) { return v << n | v >> (32 - n); };
    uint64_t bits = uint64_t(data.size()) * 8;
    data.push_back(0x80);
    while (data.size() % 64 != 56) data.push_back(0);
    for (int i = 7; i >= 0; i--) data.push_back(uint8_t(bits >> (i * 8)));
    for (size_t at = 0; at < data.size(); at += 64) {
        uint32_t w[80];
        for (int i = 0; i < 16; i++) {
            const uint8_t* b = &data[at + size_t(i) * 4];
            w[i] = uint32_t(b[0]) << 24 | b[1] << 16 | b[2] << 8 | b[3];
        }
        for (int i = 16; i < 80; i++) w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; i++) {
            uint32_t f = i < 20 ? (b & c) | (~b & d) : i < 40 || i >= 60 ? b ^ c ^ d : (b & c) | (b & d) | (c & d);
            constexpr uint32_t k[] = {0x5A827999, 0x6ED9EBA1, 0x8F1BBCDC, 0xCA62C1D6};
            uint32_t t = rol(a, 5) + f + e + k[i / 20] + w[i];
            e = d;
            d = c;
            c = rol(b, 30);
            b = a;
            a = t;
        }
        h[0] += a;
        h[1] += b;
        h[2] += c;
        h[3] += d;
        h[4] += e;
    }
    char hex[41];
    std::snprintf(hex, sizeof(hex), "%08x%08x%08x%08x%08x", h[0], h[1], h[2], h[3], h[4]);
    return hex;
}

bool ReadFile(const fs::path& path, Bytes& out) {
    std::ifstream f(path, std::ios::binary);
    out.assign(std::istreambuf_iterator<char>(f), {});
    return bool(f);
}

// under another name first, so a full disk or a closed window never leaves half a file
bool WriteFile(const fs::path& path, const Bytes& data) {
    fs::path fresh = path;
    fresh += ".tmp";
    std::ofstream f(fresh, std::ios::binary);
    f.write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
    f.close();
    std::error_code ec;
    if (f) fs::rename(fresh, path, ec);
    return f && !ec;
}

bool IsBlack(const Bytes& xbe) {
    if (xbe.size() < 0x180 || std::memcmp(xbe.data(), "XBEH", 4) != 0) return false;
    uint64_t certificate = uint64_t(Read32(&xbe[0x118])) - Read32(&xbe[0x104]);
    return certificate + 12 <= xbe.size() && Read32(&xbe[certificate + 8]) == kTitle;
}

// an Xbox disc image: a whole dump, its game partition behind the video one, or the game partition alone
class Image {
public:
    bool Open(const fs::path& path) {
        file_.open(path, std::ios::binary);
        for (uint64_t base : {uint64_t(0), uint64_t(0x18300000)}) {
            Bytes volume;
            constexpr char kMagic[] = "MICROSOFT*XBOX*MEDIA";
            if (!Read(base + 32 * kSector, kSector, volume) || std::memcmp(volume.data(), kMagic, 20) != 0) continue;
            base_ = base;
            root_ = Read32(&volume[0x14]);
            root_size_ = Read32(&volume[0x18]);
            return true;
        }
        return false;
    }

    // default.xbe goes last: once it is there the rest is too
    bool Extract(const fs::path& to) {
        files_.clear();
        if (!List(root_, root_size_, {}, 0)) return false;
        auto xbe = [](const File& f) { return f.path == fs::path("default.xbe"); };
        std::stable_partition(files_.begin(), files_.end(), [&](const File& f) { return !xbe(f); });
        if (files_.empty() || !xbe(files_.back())) return false;
        Bytes check;
        if (!Read(files_.back().at, files_.back().size, check) || !IsBlack(check)) return false;
        std::printf("      %d files\n", int(files_.size()));
        files_.pop_back();
        for (const File& f : files_)
            if (!Copy(f, to / f.path)) return false;
        return WriteFile(to / "default.xbe", check);
    }

private:
    static constexpr uint32_t kSector = 2048;
    struct File {
        fs::path path;
        uint64_t at;
        uint32_t size;
    };

    bool Read(uint64_t at, uint32_t size, Bytes& out) {
        out.resize(size);
        file_.clear();
        file_.seekg(std::streamoff(at));
        file_.read(reinterpret_cast<char*>(out.data()), size);
        return bool(file_);
    }

    // a folder's table is a tree of entries: left, right, sector, size, attributes, the name's length, the name
    bool List(uint32_t sector, uint32_t size, const fs::path& folder, int depth) {
        constexpr uint32_t kHead = 14;
        Bytes table;
        if (!size) return true;
        if (depth > 16 || size > (16u << 20) || !Read(base_ + uint64_t(sector) * kSector, size, table)) return false;
        std::vector<bool> seen(size / 4 + 1);
        std::vector<uint32_t> todo{0};
        while (!todo.empty()) {
            uint32_t at = todo.back();
            todo.pop_back();
            if (at + kHead > size || seen[at / 4]) continue;
            seen[at / 4] = true;
            uint32_t left = Read16(&table[at]);
            uint32_t right = Read16(&table[at + 2]);
            uint32_t length = table[at + 13];
            if (left == 0xFFFF || at + kHead + length > size) continue;
            if (left) todo.push_back(left * 4);
            if (right) todo.push_back(right * 4);
            std::string name(reinterpret_cast<const char*>(&table[at + kHead]), length);
            // a name is one file or folder, never a path out of assets
            if (name.empty() || name.find_first_of("/\\:") != std::string::npos || name == "." || name == "..") return false;
            std::string lower = name;
            std::transform(lower.begin(), lower.end(), lower.begin(), Lower);
            if (depth == 0 && lower == "default.xbe") name = lower;
            uint32_t start = Read32(&table[at + 4]);
            uint32_t bytes = Read32(&table[at + 8]);
            if (!(table[at + 12] & 0x10)) files_.push_back({folder / name, base_ + uint64_t(start) * kSector, bytes});
            else if (!List(start, bytes, folder / name, depth + 1)) return false;
        }
        return true;
    }

    bool Copy(const File& f, const fs::path& to) {
        std::error_code ec;
        fs::create_directories(to.parent_path(), ec);
        std::ofstream out(to, std::ios::binary);
        Bytes part;
        for (uint32_t done = 0; done < f.size;) {
            uint32_t n = std::min(f.size - done, 4u << 20);
            if (!Read(f.at + done, n, part)) return false;
            out.write(reinterpret_cast<const char*>(part.data()), n);
            done += n;
        }
        out.close();
        return bool(out);
    }

    std::ifstream file_;
    uint64_t base_ = 0;
    uint32_t root_ = 0;
    uint32_t root_size_ = 0;
    std::vector<File> files_;
};

bool ExtractImage(const fs::path& assets) {
    std::vector<fs::path> images;
    std::error_code ec;
    for (auto& e : fs::directory_iterator(assets, ec)) {
        std::string ext = Text(e.path().extension());
        std::transform(ext.begin(), ext.end(), ext.begin(), Lower);
        if (ext == ".iso" || ext == ".xiso") images.push_back(e.path());
    }
    std::sort(images.begin(), images.end());
    for (const fs::path& path : images) {
        Image image;
        std::printf("      extracting %s ...\n", Text(path.filename()).c_str());
        if (image.Open(path) && image.Extract(assets)) return true;
        std::printf("      it is not a disc image of Black for the original Xbox, or the disk is full.\n");
    }
    return false;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 3) return 1;
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    fs::path assets = argv[1];
    fs::path path = assets / "default.xbe";
    std::error_code ec;
    if (!fs::exists(path, ec) && !ExtractImage(assets)) return 1;
    Bytes xbe;
    if (!ReadFile(path, xbe) || !IsBlack(xbe)) {
        std::printf("      default.xbe is not Black for the original Xbox.\n");
        return 1;
    }
    std::string sha = Sha1(xbe);
    if (sha != kEuropeSha1) {
        std::printf("      default.xbe, sha1 %s\n", sha.c_str());
        return 0;
    }
    Bytes patch;
    Bytes original = xbe;
    if (!ReadFile(argv[2], patch) || !ApplyEuropePatch(xbe, patch.data(), patch.size()) || !IsBlack(xbe)) {
        std::printf("      the Europe default.xbe could not be converted.\n");
        return 1;
    }
    if (!WriteFile(assets / "default.europe.xbe", original) || !WriteFile(path, xbe)) {
        std::printf("      cannot write to the assets folder.\n");
        return 1;
    }
    std::printf("      Europe release: default.xbe converted, the original is default.europe.xbe\n");
    return 0;
}
