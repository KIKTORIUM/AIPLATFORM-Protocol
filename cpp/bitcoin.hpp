#pragma once
#include "bytes.hpp"
#include <set>

namespace rc {
constexpr size_t MAX_BLOCK = 4000000;
constexpr U MAX_MONEY = 2100000000000000;
struct Cursor {
    View block;
    size_t pos = 0;
    size_t left() const { return block.size() - pos; }
    View take(size_t n) {
        require(n <= left(), "truncated block");
        View v = block.substr(pos, n);
        pos += n;
        return v;
    }
    U le(size_t n) { return little(take(n)); }
    // Every use here is a count of bytes or nonempty serialized fields.
    size_t count(size_t min_width = 1) {
        U first = le(1), n = first;
        if (first >= 253) {
            n = le(first == 253 ? 2 : first == 254 ? 4 : 8);
            require(n >= (first == 253 ? 253 : first == 254 ? 65536 : MAX_H + 1),
                    "nonminimal CompactSize");
        }
        require(n <= left() / min_width, "unbounded CompactSize");
        return size_t(n);
    }
    View blob() { return take(count()); }
};

inline Buf root(std::vector<Buf> hashes) {
    require(!hashes.empty(), "no Merkle leaves");
    while (hashes.size() > 1) {
        size_t k = 0;
        for (size_t i = 0; i < hashes.size(); i += 2) {
            bool odd = i+1 == hashes.size();
            require(odd || hashes[i] != hashes[i+1], "equal Merkle siblings");
            hashes[k++] = twice(hashes[i] + hashes[odd ? i : i+1]);
        }
        hashes.resize(k);
    }
    return hashes.front();
}
inline View carrier(View script) {
    if (script.size() < 8 || byte(script[0]) != 0x6a) return {};
    size_t size = byte(script[1]), offset = 2;
    if (size == 76) {
        size = byte(script[2]);
        if (size < 76) return {};
        offset = 3;
    } else if (size == 77) {
        size = little(script.substr(2, 2));
        if (size < 256) return {};
        offset = 4;
    } else if (size > 75) return {};
    if (size < 6 || size > 1029 || script.size() != offset+size) return {};
    auto data = script.substr(offset);
    if (data.substr(0, 4) != "AIV1" || byte(data[4]) < 1 || byte(data[4]) > 3) return {};
    return data;
}
struct Event {
    Buf data;
    Buf txid; // display bytes
    size_t index, vout;
};
struct Block {
    Buf hash;
    std::vector<Event> events;
};
inline Block decode(View block, const Buf &parent) {
    require(block.size() <= MAX_BLOCK, "oversize block");
    Cursor cur{block};
    View header = cur.take(80);
    require(reverse(header.substr(4,32)) == parent, "broken parent link");
    Block result{reverse(twice(header)), {}};
    // RC3.1 only uses the standard unretargeted easy regtest target.
    require(header.substr(72,4) == unhex("ffff7f20") &&
            result.hash <= unhex("7fffff") + Buf(29, 0), "regtest proof of work");
    size_t n = cur.count(60);
    require(n > 0, "empty block");
    size_t stripped = cur.pos;
    std::vector<Buf> txids, leaves;
    bool has_witness = false;
    View reserved, commitment;
    const Buf null_outpoint = Buf(32, 0) + Buf(4, char(255));
    for (size_t t = 0; t < n; ++t) {
        auto start = cur.pos;
        View version = cur.take(4);
        require(cur.left() > 0, "missing input count");
        bool wit = block[cur.pos] == 0;
        if (wit) {
            require(cur.le(2) == 256, "SegWit marker or flag");
            has_witness = true;
        }
        size_t body = cur.pos;
        size_t inputs = cur.count(41);
        require(inputs && (t || inputs == 1), "input count");
        std::set<View> prevouts;
        for (size_t i = 0; i < inputs; ++i) {
            View prev = cur.take(36);
            require((prev == null_outpoint) == (t == 0), "misplaced coinbase");
            require(prevouts.insert(prev).second, "duplicate input");
            View script = cur.blob();
            require(t || (script.size() >= 2 && script.size() <= 100), "coinbase script");
            cur.take(4);
        }
        size_t outputs = cur.count(9);
        require(outputs, "missing outputs");
        size_t returns = 0, vout = 0;
        U total = 0;
        View packet;
        for (size_t i = 0; i < outputs; ++i) {
            U value = cur.le(8);
            require(value <= MAX_MONEY - total, "output value");
            total += value;
            View script = cur.blob();
            if (script.empty() || byte(script[0]) != 0x6a) continue;
            ++returns;
            if (!t && script.size() >= 38 && script.substr(0,6) == unhex("6a24aa21a9ed"))
                commitment = script.substr(6,32);
            if (t && !value) {
                packet = carrier(script);
                vout = i;
            }
        }
        View main = block.substr(body, cur.pos - body);
        if (wit) {
            bool any = false;
            for (size_t i = 0; i < inputs; ++i) {
                size_t items = cur.count();
                any |= items != 0;
                if (!t) require(items == 1, "coinbase witness count");
                for (size_t j = 0; j < items; ++j) {
                    View item = cur.blob();
                    if (!t) reserved = item;
                }
            }
            require(any, "superfluous witness serialization");
        }
        View lock = cur.take(4);
        stripped += 8 + main.size();
        txids.push_back(twice(Buf(version).append(main).append(lock)));
        leaves.push_back(!t ? Buf(32,0) : wit ? twice(block.substr(start,cur.pos-start)) : txids.back());
        if (t && returns == 1 && !packet.empty())
            result.events.push_back({Buf(packet), reverse(txids.back()), t, vout});
    }
    require(!cur.left() && 3*stripped + block.size() <= MAX_BLOCK, "trailing bytes or weight");
    require(root(std::move(txids)) == header.substr(36,32), "header Merkle root");
    if (has_witness || !commitment.empty())
        require(reserved.size() == 32 && twice(root(std::move(leaves)).append(reserved)) == commitment,
                "BIP141 commitment");
    return result;
}
} // namespace rc
