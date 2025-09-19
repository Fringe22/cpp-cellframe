#include "DapCommonInterface.h"
#include <sstream>
#include <iomanip>
#include <cstring>
#include <cstdint>
// Use SDK inline helpers only inside this TU to avoid leaking includes
#include <dap_hash.h>

DapCommonInterface::DapCommonInterface()
{
}

DapCommonInterface::~DapCommonInterface()
{
}

std::string DapCommonInterface::calculateSHA3Hash(const char* data, size_t size)
{
    if (!data || size == 0) {
        return "";
    }

    // Use SDK fast hash (Keccak-256) and convert to 0x-prefixed string
    dap_hash_fast_t hashFast = {};
    dap_hash_fast(data, size, &hashFast);
    char* hashStr = dap_hash_fast_to_str_new(&hashFast);
    std::string result(hashStr ? hashStr : "");
    DAP_DELETE(hashStr);
    return result;
}

std::string DapCommonInterface::calculateSHA256Hash(const char* data, size_t size)
{
    if (!data || size == 0) {
        return "0x";
    }

    // Use sphincsplus sha256 C function (no Qt)
    unsigned char out[32];
    sha256(out, reinterpret_cast<const uint8_t*>(data), size);
    return "0x" + bytesToHex(out, 32);
}

std::string DapCommonInterface::bytesToHex(const unsigned char* bytes, size_t length)
{
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (size_t i = 0; i < length; ++i) {
        oss << std::setw(2) << static_cast<unsigned int>(bytes[i]);
    }
    return oss.str();
}

