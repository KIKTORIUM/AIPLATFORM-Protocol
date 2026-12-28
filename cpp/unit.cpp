#include "registry.hpp"
#include <fstream>
#include <iostream>

// Test the registry directly with public packets extracted from validated blocks.
// Mutations here are synthetic operations. No modified block is trusted.
namespace rc {
unsigned checks = 0;
void test(bool ok, const char *why) {
    require(ok,why);
    ++checks;
}
void rejection(Registry r, Event e, const char *expected) {
    auto before = r.digest();
    test(r.apply(e,Buf(32,0)) == expected,expected);
    test(before == r.digest(),"rejection changed state");
}
void tests(const char *archive) {
    std::ifstream trust("pins.tsv");
    Buf anchor;
    require(bool(trust >> anchor),"pins");
    Registry reg(unhex(anchor));
    // A distinct example anchor checks the registry genesis derivation.
    Registry example(unhex("1b39e13b7c4b2fdc510bc4e6e3ec2aad2b1e307ef6638e05dd357aae39d5ad62"));
    test(hex(example.g)=="e60ad0f0cf0ce2c68318b78614d290c1eb89c3bda53832a2bc4c7e25388cd5d4",
         "other deployment genesis");
    test(hex(list({u(23),u(24),u(256),u(65536),u(MAX_H+1)}))==
         "851718181901001a000100001b0000000100000000","CBOR widths");
    test(!label("-abc") && !label("x-") && !label("a.b") && !label("a\x80") &&
         !label(Buf(64,'a')) && label("y-x4"),"ASCII label");
    bool duplicate = false;
    try { root({Buf(32,0), Buf(32,0)}); } catch(const std::runtime_error &) {duplicate=true;}
    test(duplicate,"duplicate Merkle siblings");
    std::ifstream in(archive);
    Buf parent = BTC0, line;
    U h = 0;
    std::vector<std::pair<U,Event>> commits;
    bool timing = false, transferred = false;
    while (std::getline(in,line)) {
        auto block = decode(unhex(line),parent);
        parent = block.hash;
        ++h;
        if (h == 120) test(hex(parent)==anchor,"test anchor");
        reg.advance();
        example.advance();
        for (const auto &e : block.events) {
            auto type = byte(e.data.at(4));
            Event changed = e;
            changed.data.back() ^= 1;
            rejection(reg,changed,"SIGNATURE");
            changed = e;
            changed.data.replace(changed.data.size()-32,32,32,char(255));
            rejection(reg,changed,"SIGNATURE");
            changed = e;
            changed.data.replace(5,32,32,0);
            rejection(reg,changed,"KEY");
            changed = e;
            changed.data.resize(6);
            rejection(reg,changed,"WIRE");
            rejection(example,e,"SIGNATURE");
            if (type != 1) {
                changed = e;
                changed.data[37] = char(0xe1);
                rejection(reg,changed,"WIRE");
            }
            if (type == 3) {
                changed = e;
                changed.data.replace(changed.data.size()-96,32,32,0);
                rejection(reg,changed,"KEY");
                changed = e;
                changed.data[changed.data.size()-104] = char(255);
                rejection(reg,changed,"WIRE");
            }
            const auto verdict = reg.apply(e,parent);
            if (type == 1) {
                test(verdict=="ACCEPT","test commitment");
                commits.emplace_back(h,e);
                rejection(reg,e,"DUPLICATE");
                rejection(Registry(unhex(anchor)),e,"INACTIVE");
            }
            if (type == 2 && !timing) {
                auto it = std::find_if(commits.begin(), commits.end(), [&](const auto &pair){
                    return pair.second.data.substr(5,32) == e.data.substr(5,32);
                });
                require(it!=commits.end(),"missing actor");
                auto &[included,commit] = *it;
                Registry isolated(unhex(anchor));
                for (U n=0;n<included;++n) isolated.advance();
                test(isolated.apply(commit,parent)=="ACCEPT","isolated inclusion");
                for (int age=0;age<=145;++age) {
                    if (age) isolated.advance();
                    if (age==5) rejection(isolated,e,"IMMATURE");
                    if (age==6 || age==144) {
                        auto eligible = isolated;
                        test(eligible.apply(e,parent)=="ACCEPT","maturity endpoint");
                        if (age==6) rejection(eligible,commit,"CONSUMED");
                    }
                    if (age==145) rejection(isolated,e,"NO_COMMIT");
                }
                timing = true;
            }
            if (type==3 && verdict=="ACCEPT") {
                rejection(reg,e,"AUTHORITY");
                transferred = true;
            }
        }
    }
    require(in.eof() && timing && transferred,"test fixture incomplete");
    std::cout << checks << " application, encoding and Merkle assertions passed with libsodium "
              << sodium_version_string() << '\n';
}
} // namespace rc
int main(int argc, char **argv) {
    try {
        rc::require(argc == 2 && sodium_init() >= 0,"run unit with final.hex");
        rc::tests(argv[1]);
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "FAILED " << e.what() << '\n';
        return 1;
    }
}
