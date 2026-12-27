#include "update_check.h"

#include <bcrypt.h>

#include <cstring>
#include <vector>

#include "net.h"

#pragma comment(lib, "bcrypt.lib")

namespace vcapp::update {

const char* const kPublicKey = "76aef1865012bd1d9100c502aefbc30641dee25282b99d19bb045918bed17ee6"
                               "43c3333b8c4491cbac8b5c16b1eb51ec645840e578173dacaf93e9e4c8d601ee";

namespace {

constexpr std::size_t kMostText = 1024, kHalf = 32; // (P-256: 32 bytes a number)

// `text` of `count` bytes in lowercase hex into `out`: false for anything else
bool from_hex(const std::string& text, std::size_t count, std::vector<unsigned char>& out)
{
    if (text.size() != count * 2)
        return false;
    out.clear();
    unsigned value = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')))
            return false;
        value = (value << 4) | static_cast<unsigned>(c <= '9' ? c - '0' : c - 'a' + 10);
        if (i % 2 == 1)
            out.push_back(static_cast<unsigned char>(value)), value = 0;
    }
    return true;
}

// `signature` (r then s) is `key`'s over `text`'s SHA-256
bool signed_by(const char* key, const std::string& text, const std::string& signature)
{
    std::vector<unsigned char> point, sig, digest;
    if (!from_hex(key, kHalf * 2, point) || !from_hex(signature, kHalf * 2, sig) || !from_hex(net::sha256_hex(text), kHalf, digest))
        return false;
    std::vector<unsigned char> blob(sizeof(BCRYPT_ECCKEY_BLOB) + point.size());
    const BCRYPT_ECCKEY_BLOB head{BCRYPT_ECDSA_PUBLIC_P256_MAGIC, static_cast<ULONG>(kHalf)};
    std::memcpy(blob.data(), &head, sizeof head);
    std::memcpy(blob.data() + sizeof head, point.data(), point.size());
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_KEY_HANDLE handle = nullptr;
    const bool good = BCryptOpenAlgorithmProvider(&alg, BCRYPT_ECDSA_P256_ALGORITHM, nullptr, 0) == 0 &&
                      BCryptImportKeyPair(alg, nullptr, BCRYPT_ECCPUBLIC_BLOB, &handle, blob.data(), static_cast<ULONG>(blob.size()), 0) == 0 &&
                      BCryptVerifySignature(handle, nullptr, digest.data(), static_cast<ULONG>(digest.size()), sig.data(),
                                            static_cast<ULONG>(sig.size()), 0) == 0;
    if (handle != nullptr)
        BCryptDestroyKey(handle);
    if (alg != nullptr)
        BCryptCloseAlgorithmProvider(alg, 0);
    return good;
}

// The line at `at` when it starts with `label`: the rest of it into `value`, `at` past its line end
bool take(const std::string& text, std::size_t& at, const std::string& label, std::string& value)
{
    const std::size_t end = text.find('\n', at);
    if (end == std::string::npos || text.compare(at, label.size(), label) != 0 || end < at + label.size())
        return false;
    value = text.substr(at + label.size(), end - at - label.size());
    at = end + 1;
    return true;
}

} // namespace

bool read_manifest(const std::string& text, const std::string& version, Manifest& out, const char* key)
{
    out = Manifest{};
    if (text.size() > kMostText)
        return false;
    std::string title, says, file, size, hash, signature;
    std::size_t at = 0;
    if (!take(text, at, "Tsunagi update", title) || !take(text, at, "version ", says) || !take(text, at, "file ", file) ||
        !take(text, at, "size ", size) || !take(text, at, "sha256 ", hash))
        return false;
    const std::string lines = text.substr(0, at);
    if (!take(text, at, "signature ", signature) || at != text.size() || !signed_by(key, lines, signature))
        return false;
    std::vector<unsigned char> digest;
    if (!title.empty() || says != version || file != kSetup || !from_hex(hash, kHalf, digest) || size.empty() || size.size() > 10 ||
        size.find_first_not_of("0123456789") != std::string::npos)
        return false;
    out.size = std::stoull(size);
    out.sha256 = hash;
    return true;
}

bool matches(const std::string& data, const Manifest& manifest)
{
    return !manifest.sha256.empty() && data.size() == manifest.size && net::sha256_hex(data) == manifest.sha256;
}

HANDLE open_checked(const std::wstring& path, const Manifest& manifest)
{
    // (read shared only: no write or delete while it's open)
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return file;
    LARGE_INTEGER size{};
    std::string data;
    DWORD got = 0;
    bool good = GetFileSizeEx(file, &size) != FALSE && static_cast<std::uint64_t>(size.QuadPart) == manifest.size;
    if (good) {
        data.resize(static_cast<std::size_t>(size.QuadPart));
        good = ReadFile(file, data.data(), static_cast<DWORD>(data.size()), &got, nullptr) != FALSE && got == data.size() && matches(data, manifest);
    }
    if (good)
        return file;
    CloseHandle(file);
    return INVALID_HANDLE_VALUE;
}

} // namespace vcapp::update
