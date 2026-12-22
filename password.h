#pragma once
// Hash mật khẩu bằng Argon2id (thư viện Monocypher).
// Định dạng lưu: argon2id$<salt hex>$<hash hex>
#include "monocypher.h"
#include <cstdint>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

namespace pw {

const int SALT_SIZE = 16;
const int HASH_SIZE = 32;
const std::string PREFIX = "argon2id$";

inline std::string toHex(const std::vector<uint8_t>& bytes) {
    const char* digits = "0123456789abcdef";
    std::string out;
    for (uint8_t b : bytes) {
        out += digits[b >> 4];
        out += digits[b & 15];
    }
    return out;
}

inline std::vector<uint8_t> fromHex(const std::string& hex) {
    std::vector<uint8_t> out;
    for (size_t i = 0; i + 1 < hex.size(); i += 2)
        out.push_back((uint8_t)std::strtol(hex.substr(i, 2).c_str(), nullptr, 16));
    return out;
}

inline std::vector<uint8_t> derive(const std::string& pass, const std::vector<uint8_t>& salt) {
    crypto_argon2_config config;
    config.algorithm = CRYPTO_ARGON2_ID;
    config.nb_blocks = 19456;   // 19 MiB bộ nhớ cho mỗi lần hash
    config.nb_passes = 2;
    config.nb_lanes  = 1;

    crypto_argon2_inputs inputs;
    inputs.pass      = (const uint8_t*)pass.data();
    inputs.pass_size = (uint32_t)pass.size();
    inputs.salt      = salt.data();
    inputs.salt_size = (uint32_t)salt.size();

    std::vector<uint64_t> workArea((size_t)config.nb_blocks * 128);   // 1 block = 1024 byte
    std::vector<uint8_t> hash(HASH_SIZE);
    crypto_argon2(hash.data(), HASH_SIZE, workArea.data(), config, inputs, crypto_argon2_no_extras);
    return hash;
}

// Tạo chuỗi hash để lưu vào database, mỗi lần dùng một salt ngẫu nhiên mới
inline std::string hash(const std::string& pass) {
    std::random_device rd;
    std::vector<uint8_t> salt(SALT_SIZE);
    for (uint8_t& b : salt) b = (uint8_t)(rd() & 0xFF);
    return PREFIX + toHex(salt) + "$" + toHex(derive(pass, salt));
}

// Kiểm tra mật khẩu người dùng nhập với chuỗi hash đã lưu
inline bool verify(const std::string& pass, const std::string& stored) {
    if (stored.compare(0, PREFIX.size(), PREFIX) != 0) return false;
    size_t sep = stored.find('$', PREFIX.size());
    if (sep == std::string::npos) return false;

    std::vector<uint8_t> salt = fromHex(stored.substr(PREFIX.size(), sep - PREFIX.size()));
    std::vector<uint8_t> expected = fromHex(stored.substr(sep + 1));
    if ((int)salt.size() != SALT_SIZE || (int)expected.size() != HASH_SIZE) return false;

    // So sánh với thời gian cố định, không để lộ thông tin qua tốc độ trả lời
    return crypto_verify32(derive(pass, salt).data(), expected.data()) == 0;
}

}
