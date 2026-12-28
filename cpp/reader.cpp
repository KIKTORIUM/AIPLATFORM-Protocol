#include "registry.hpp"
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

namespace rc {
// Historical replay only. All trust inputs arrive separately from the archive.
constexpr U ARCHIVE_LIMIT = 128ULL*1024*1024;
constexpr U HEIGHT_LIMIT = 10000;
Buf line(std::istream &stream, U &bytes_read) {
    Buf s;
    char c;
    while (stream.get(c)) {
        require(++bytes_read <= ARCHIVE_LIMIT, "archive byte limit");
        if (c == '\n') break;
        require(s.size() < 2*MAX_BLOCK, "oversize line");
        s += c;
    }
    require(!s.empty() && !stream.bad(), "missing or empty line");
    return s;
}
Buf replay(Buf anchor, Buf name, Buf id, View height, Buf pin, const char *file) {
    require(label(id) && label(name), "case or label");
    require(anchor.size() == 32 && pin.size() == 32, "hash width");
    U target = 0;
    auto end = height.data()+height.size();
    auto parsed = std::from_chars(height.data(), end, target);
    require(parsed.ec == std::errc{} && parsed.ptr == end && target >= 121 && target <= HEIGHT_LIMIT
            && height.front() != '0', "target height");
    require(std::filesystem::is_regular_file(file), "regular archive required");
    auto length = std::filesystem::file_size(file);
    require(length <= ARCHIVE_LIMIT, "archive byte limit");
    std::ifstream in(file, std::ios::binary);
    require(in.good(), "archive unavailable");
    Registry registry(anchor);
    Buf last = BTC0;
    U bytes_read = 0, blocks_read = 0;
    for (U h = 1; h <= target; ++h) {
        auto b = decode(unhex(line(in,bytes_read)), last);
        require(h != 120 || b.hash == anchor, "anchor mismatch");
        ++blocks_read;
        registry.advance();
        for (auto &event : b.events) registry.apply(event, b.hash);
        last = b.hash;
    }
    require(in.peek() == std::char_traits<char>::eof() && !in.bad() && bytes_read == length,
            "extra data or I/O error");
    require(last == pin, "tip mismatch");
    auto [owner,revision] = registry.lookup(name);
    std::ostringstream out;
    out << "{\"id\":\"" << id << "\",\"height\":" << target
        << ",\"blocksRead\":" << blocks_read
        << ",\"status\":\"" << (owner.empty() ? "UNREGISTERED_AT_BLOCK" : "OWNED_AT_BLOCK") << "\""
        << ",\"hash\":\"" << hex(last) << "\",\"state\":\"" << hex(registry.digest())
        << "\",\"owner\":" << (owner.empty() ? "null" : "\""+owner+"\"")
        << ",\"revision\":" << (owner.empty() ? "null" : std::to_string(revision))
        << ",\"accepted\":" << registry.accepted << ",\"refused\":" << registry.refused
        << ",\"subject\":\"" << name << ".ai\",\"profile\":\"" << PROFILE
        << "\",\"network\":\"regtest\",\"bitcoinGenesis\":\"" << hex(BTC0)
        << "\",\"anchor\":\"" << hex(anchor) << "\",\"G\":\"" << hex(registry.g)
        << "\",\"trace\":\"" << hex(registry.trace)
        << "\",\"freshness\":\"NOT_ESTABLISHED\",\"finality\":\"NOT_ESTABLISHED\",\"reasons\":{";
    bool first = true;
    for (auto &[reason,count] : registry.reasons) {
        if (!first) out << ",";
        first = false;
        out << "\"" << reason << "\":" << count;
    }
    out << "}}\n";
    return out.str();
}
} // namespace rc

int main(int argc, char **argv) {
    try {
        rc::require(argc == 7, "usage: reader ANCHOR BARE_LABEL CASE HEIGHT TIP FILE.hex");
        rc::require(sodium_init() >= 0, "libsodium initialization");
        auto json = rc::replay(rc::unhex(argv[1]), argv[2], argv[3], argv[4], rc::unhex(argv[5]), argv[6]);
        std::cout << json;
        return std::cout ? 0 : 1;
    } catch (const std::exception &error) {
        std::cerr << "UNKNOWN: " << error.what() << '\n';
        return 1;
    }
}
