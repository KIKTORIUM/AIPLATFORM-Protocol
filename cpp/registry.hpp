#pragma once
#include "bitcoin.hpp"
#include <map>

namespace rc {
inline constexpr auto PROFILE = "AIP-OPEN-REGISTRY-EXP-3-CANDIDATE-2";
inline constexpr auto TIMED = "AIP-SIGNED-COMMITMENT-EXP-3-CANDIDATE-1";
inline constexpr auto POLICY = "IMMUTABLE-OPEN";
inline const Buf SPKI = unhex("302a300506032b6570032100");
inline Buf message(View tag, const Buf &p) {
    return list({txt("AIPLATFORM"), txt("EXP-3"), txt(tag), p});
}
inline Buf f(View tag, const Buf &p) { return sha(message(tag, p)); }
inline Buf ident(View tag, const Buf &p) {
    return sha(list({txt("AIPLATFORM"), txt("EXP-1"), txt(tag), p}));
}
inline Buf genesis(const Buf &salt) {
    auto base = f("GENESIS", list({u(3), txt("AIP-REGISTRY-EXP-3"), txt("AIP-ED25519-STRICT-1"),
        txt("AIP-REGISTRATION-COMMITMENT-EXP-3"), txt("btc-regtest"), bin(salt), txt("ai"),
        txt(POLICY), u(6), u(144), u(100000), u(100000), Buf(1,char(0xf4))}));
    auto life = f("LIFECYCLE-GENESIS", list({bin(base), txt(TIMED),
        txt("AIP-REGISTRATION-LIFECYCLE-CANDIDATE-1"), u(12), u(6), u(144), u(MAX_H)}));
    return f("OPEN-REGISTRY-RULES", list({bin(life), txt(PROFILE), txt("CONSUMED-COMMITMENT-GUARD-1")}));
}
inline bool label(View s) {
    if (s.empty() || s.size() > 63 || s.front() == '-' || s.back() == '-') return false;
    for (unsigned char c : s)
        if (!(('a' <= c && c <= 'z') || ('0' <= c && c <= '9') || c == '-')) return false;
    return true;
}
inline bool point(View p) {
    return p.size() == 32 && crypto_core_ed25519_is_valid_point(raw(p)) == 1;
}
inline bool signature(View key, View sig, View msg) {
    static const Buf order = unhex("1000000000000000000000000000000014def9dea2f79cd65812631a5cf5d3ed");
    return sig.size() == 64 && key.size() == 32 && point(sig.substr(0,32))
        && reverse(sig.substr(32)) < order
        && crypto_sign_ed25519_verify_detached(raw(sig), raw(msg), msg.size(), raw(key)) == 0;
}

class Registry {
    using Key = std::pair<Buf, Buf>; // SPKI, commitment in unsigned byte order
    struct Name { Buf id, instance, owner; U revision; };
    struct Pending { Buf id; U from, deadline, included, mature, expires; };
    std::map<Buf, Name> names;
    std::map<Key, Pending> pending;
    std::map<Key, U> consumed;
    U height = 0;

    Buf decide(View data) {
        if (height < 121) return "INACTIVE";
        auto type = byte(data[4]);
        View b = data.substr(5);
        if (type == 1 && b.size() != 132) return "WIRE";
        size_t fixed = type == 2 ? 128 : 136;
        if (type != 1 && (b.size() <= fixed || b.size() > fixed+63)) return "WIRE";
        Buf actor = SPKI + Buf(b.substr(0,32));
        View sig = b.substr(b.size()-64);
        Buf p, tag, commitment, name, id, instance, to;
        U from = 0, revision = 0;
        if (type == 1) {
            commitment = b.substr(32,32);
            from = big(b.substr(64,4));
            if (from + 12 > MAX_H || height + 144 > MAX_H) return "OVERFLOW";
            if (height < from) return "EARLY";
            if (height > from+12) return "LATE";
            p = list({txt(TIMED), bin(g), bin(actor), bin(commitment), u(from)});
            tag = "TIMED-REGISTRATION-COMMIT";
        } else {
            name = b.substr(32,b.size()-fixed);
            if (!label(name)) return "WIRE";
            auto after = 32 + name.size();
            id = ident("NAME", list({bin(g), txt("ai"), txt(name)}));
            instance = ident("INSTANCE", list({bin(id), u(0)}));
            if (type == 2) {
                View secret = b.substr(after,32);
                p = list({u(3), bin(g), u(2), bin(actor), txt("ai"), txt(name), bin(secret)});
                tag = "REGISTRATION-REVEAL";
                commitment = f("REGISTRATION-COMMITMENT",
                    list({bin(g), txt("ai"), txt(name), bin(actor), bin(secret)}));
            } else {
                revision = big(b.substr(after,8));
                if (revision > MAX_UINT) return "WIRE";
                to = SPKI + Buf(b.substr(after+8,32));
                p = list({u(3), bin(g), u(3), bin(actor), txt("ai"), txt(name),
                          bin(instance), u(revision), bin(to)});
                tag = "OWNERSHIP-TRANSFER";
            }
        }
        auto actor_point = b.substr(0,32);
        if (!point(actor_point) || (type == 3 && !point(View(to).substr(12)))) return "KEY";
        if (!signature(actor_point, sig, message(tag,p))) return "SIGNATURE";

        Key key{actor, commitment};
        if (type == 1) {
            if (consumed.count(key)) return "CONSUMED";
            if (pending.count(key)) return "DUPLICATE";
            if (pending.size()+consumed.size() >= 100000) return "PENDING_LIMIT";
            auto commit_id = sha(list({p, bin(sig)}));
            pending.emplace(key, Pending{commit_id, from, from+12, height, height+6, height+144});
        } else if (type == 2) {
            auto it = pending.find(key);
            if (it == pending.end()) return "NO_COMMIT";
            if (height < it->second.mature) return "IMMATURE";
            if (names.count(name)) return "TAKEN";
            if (names.size() >= 100000) return "NAME_LIMIT";
            names.emplace(name, Name{id,instance,actor,0});
            if (height <= it->second.deadline) consumed.emplace(key,it->second.deadline);
            pending.erase(it);
        } else {
            auto it = names.find(name);
            if (it == names.end()) return "NO_NAME";
            auto &entry = it->second;
            if (entry.owner != actor) return "AUTHORITY";
            if (entry.instance != instance) return "INSTANCE";
            if (entry.revision != revision) return "REVISION";
            if (entry.revision == MAX_UINT) return "REVISION_LIMIT";
            entry.owner = to;
            ++entry.revision;
        }
        return "ACCEPT";
    }

public:
    const Buf salt, g, zone;
    Buf trace;
    U accepted = 0, refused = 0;
    std::map<Buf,U> reasons;
    explicit Registry(const Buf &anchor)
        : salt(sha(list({txt("KIKTOR-LAB"),txt("REGTEST-AIV1-1"),bin(BTC0),u(120),bin(anchor),u(121)}))),
          g(genesis(salt)), zone(ident("NAMESPACE",list({bin(g),txt("ai")}))),
          trace(sha(list({txt("AIV1-REGTEST-DECISIONS-1"),bin(salt)}))) {
        require(anchor.size() == 32, "anchor width");
    }
    void advance() {
        require(height < MAX_H, "height overflow");
        ++height;
        for (auto it = pending.begin(); it != pending.end(); )
            if (it->second.expires < height) it = pending.erase(it); else ++it;
        for (auto it = consumed.begin(); it != consumed.end(); )
            if (it->second < height) it = consumed.erase(it); else ++it;
    }
    Buf apply(const Event &event, const Buf &hash) {
        require(event.data.size() >= 6 && event.data.substr(0,4) == "AIV1" &&
                byte(event.data[4]) >= 1 && byte(event.data[4]) <= 3, "unselected event");
        auto decision = decide(event.data);
        if (decision == "ACCEPT") ++accepted;
        else { ++refused; ++reasons[decision]; }
        trace = sha(list({bin(trace),u(height),bin(hash),u(event.index),bin(event.txid),
                          u(event.vout),u(byte(event.data[4])),txt(decision)}));
        return decision;
    }
    auto lookup(const Buf &name) const {
        auto it = names.find(name);
        return it == names.end() ? std::pair<Buf,U>{"",0}
             : std::pair<Buf,U>{hex(it->second.owner),it->second.revision};
    }
    Buf digest() const {
        Buf rows = list({txt("AIPLATFORM"),txt("EXP-3"),txt("OPEN-REGISTRY-STATE-CANDIDATE-2"),
                         bin(g),u(height)});
        rows += list({txt("ai"),txt(hex(zone)),txt(POLICY),u(names.size()),u(pending.size()),
                      u(consumed.size())});
        for (const auto &[name,n] : names)
            rows += list({u(1),txt("ai"),txt(name),bin(n.id),bin(n.instance),bin(n.owner),u(n.revision)});
        for (const auto &[key,p] : pending)
            rows += list({u(2),bin(p.id),bin(key.first),bin(key.second),u(p.from),u(p.deadline),
                          u(p.included),u(p.mature),u(p.expires)});
        for (const auto &[key,until] : consumed)
            rows += list({u(3),bin(key.first),bin(key.second),u(until)});
        return sha(rows);
    }
};
} // namespace rc
