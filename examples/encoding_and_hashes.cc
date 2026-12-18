#include "co/base64.h"
#include "co/byte_order.h"
#include "co/md5.h"
#include "co/murmur_hash.h"
#include "co/print.h"
#include "co/sha256.h"

#include <cstring>

int main() {
    const co::string binary("\x00\xff\x10\x41", 4);
    const auto encoded = co::base64_encode(binary);
    co::println("Base64=", encoded);
    if (encoded != "AP8QQQ==" || co::base64_decode(encoded) != binary) return 1;
    // Both malformed padding and empty input yield an empty result.
    if (!co::base64_decode("AA=A").empty() || !co::base64_decode("").empty()) return 1;

    const auto md5 = co::md5sum("abc");
    const auto sha = co::sha256sum("abc");
    const auto murmur = co::murmur_hash("abc", 3);
    co::println("MD5=", md5, "\nSHA-256=", sha, "\nMurmurHash=", murmur);
    if (md5 != "900150983cd24fb0d6963f7d28e17f72" ||
        sha != "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") return 1;
    // coost selects MurmurHash64A or MurmurHash2 by word size, with seed zero.
    if (murmur != (sizeof(size_t) == 8 ? 0x9cc9c33498a95efbULL : 0x13577c9bU)) return 1;

    const uint32 host = 0x12345678;
    const uint32 network = co::hton32(host);
    if (std::memcmp(&network, "\x12\x34\x56\x78", 4) || co::ntoh32(network) != host) return 1;
    co::println("hash vectors and network bytes verified");
    return 0;
}
