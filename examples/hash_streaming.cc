#include "co/base64.h"
#include "co/md5.h"
#include "co/print.h"
#include "co/sha256.h"

#include <algorithm>

static co::string hex_bytes(const co::string& bytes) {
    const char digits[] = "0123456789abcdef";
    co::string result;
    for (size_t i = 0; i < bytes.size(); ++i) {
        const auto byte = static_cast<unsigned char>(bytes[i]);
        result += digits[byte >> 4];
        result += digits[byte & 15];
    }
    return result;
}

static bool check(const co::string& input, const char* md5, const char* sha) {
    if (co::md5sum(input) != md5 || co::sha256sum(input) != sha ||
        co::base64_decode(co::base64_encode(input)) != input) return false;
    for (size_t chunk : {1, 7, 63, 64, 65, 256}) {
        co::md5_ctx_t m;
        co::sha256_ctx_t s;
        co::md5_init(&m);
        co::sha256_init(&s);
        for (size_t offset = 0; offset < input.size(); offset += chunk) {
            const size_t n = (std::min)(chunk, input.size() - offset);
            co::md5_update(&m, input.data() + offset, n);
            co::sha256_update(&s, input.data() + offset, n);
        }
        uint8 a[16], b[32];
        co::md5_final(&m, a);
        co::sha256_final(&s, b);
        const co::string raw_md5(reinterpret_cast<const char*>(a), sizeof(a));
        const co::string raw_sha(reinterpret_cast<const char*>(b), sizeof(b));
        if (raw_md5 != co::md5digest(input) || raw_sha != co::sha256digest(input) ||
            hex_bytes(raw_md5) != md5 || hex_bytes(raw_sha) != sha) return false;
    }
    co::println("verified bytes=", input.size(), " chunk sizes=1,7,63,64,65,256");
    return true;
}

int main() {
    co::string binary;
    for (int i = 0; i < 256; ++i) binary += static_cast<char>(i);
    if (!check("", "d41d8cd98f00b204e9800998ecf8427e",
               "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") ||
        !check(binary, "e2c865db4162bed963bfaa9ef6ac18f0",
               "40aff2e9d2d8922e47afd4648e6967497158785fbd1da870e7110266bf944880")) {
        co::println("Digest or Base64 round-trip mismatch");
        return 1;
    }
    const auto encoded = co::base64_encode(co::sha256digest(binary));
    co::println("SHA-256 Base64=", encoded);
    return encoded == "QK/y6dLYki5Hr9RkjmlnSXFYeF+9Hahw5xECZr+USIA=" ? 0 : 1;
}
