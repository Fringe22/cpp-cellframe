#include "DapWalletInterface.h"
#include "dap_sign.h"
#include <DapLogCpp/DapLog.h>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <algorithm>
#include <cerrno>
#include <unistd.h>

#define LOG_TAG "DapWalletInterface"

const std::map<std::string, uint64_t> DapWalletInterface::NETWORKS_ID = {
    {"Backbone", 0x0404202200000000},
    {"KelVPN",   0x1807202300000000},
    {"mileena",  0x000000000000cccc},
    {"raiden",   0x000000000000bbbb},
    {"riemann",  0x000000000000dddd},
    {"subzero",  0x000000000000acca}
};

/**
 * @brief Escape a string for JSON embedding
 */
static std::string jsonEscape(const std::string &s)
{
    std::string result;
    result.reserve(s.size() + 10);
    for(char c : s)
    {
        switch(c)
        {
            case '"':  result += "\\\""; break;
            case '\\': result += "\\\\"; break;
            case '\n': result += "\\n";  break;
            case '\r': result += "\\r";  break;
            case '\t': result += "\\t";  break;
            default:   result += c;      break;
        }
    }
    return result;
}

/**
 * @brief Split string by delimiter
 */
static std::vector<std::string> splitString(const std::string &str, const std::string &delimiter)
{
    std::vector<std::string> result;
    size_t start = 0;
    size_t end = str.find(delimiter);
    while(end != std::string::npos)
    {
        std::string token = str.substr(start, end - start);
        // Trim whitespace
        size_t first = token.find_first_not_of(" \t");
        if(first != std::string::npos)
        {
            size_t last = token.find_last_not_of(" \t");
            result.push_back(token.substr(first, last - first + 1));
        }
        start = end + delimiter.length();
        end = str.find(delimiter, start);
    }
    std::string token = str.substr(start);
    size_t first = token.find_first_not_of(" \t");
    if(first != std::string::npos)
    {
        size_t last = token.find_last_not_of(" \t");
        result.push_back(token.substr(first, last - first + 1));
    }
    return result;
}

std::string DapWalletInterface::getWalletList(const std::vector<std::string> &pathList)
{
    auto getWallets = [](const std::string &path) -> std::map<std::string, fs::path>
    {
        std::map<std::string, fs::path> result;
        if(!fs::exists(path))
        {
            return result;
        }
        if(!fs::is_directory(path))
        {
            return result;
        }
        for(const auto &entry : fs::directory_iterator(path))
        {
            if(fs::is_regular_file(entry.status()))
            {
                fs::path file = entry.path();
                std::string extension = file.extension().string();
                if(extension != ".dwallet")
                {
                    continue;
                }
                std::string fileName = file.stem().string();
                result[fileName] = file;
            }
        }
        return result;
    };

    // Build JSON array manually
    std::string json = "[";
    bool firstEntry = true;

    for(const std::string &path : pathList)
    {
        std::map<std::string, fs::path> pathMap = getWallets(path);
        for(const auto &[key, filePath] : pathMap)
        {
            std::string status = getWalletStatus(filePath);
            if(status == "Invalid")
            {
                dapWarning() << "Wallet" << key << "has a problem. Status:" << status;
                continue;
            }

            std::string parentPath = filePath.parent_path().string();

            if(!firstEntry) json += ",";
            firstEntry = false;

            json += "{\"name\":\"" + jsonEscape(key) + "\","
                    "\"path\":\"" + jsonEscape(parentPath) + "\","
                    "\"status\":\"" + jsonEscape(status) + "\"";

            // Add public key hash
            std::string publicKeyHash = getWalletPublicKeyHash(key, parentPath);
            if(!publicKeyHash.empty())
            {
                json += ",\"publicKeyHash\":\"" + jsonEscape(publicKeyHash) + "\"";
            }

            std::string signs = getWalletSigns(filePath);
            if(!signs.empty())
            {
                json += ",\"signs\":\"" + jsonEscape(signs) + "\"";
                bool deprecated = isSignDeprecated(signs);
                json += std::string(",\"signDeprecated\":") + (deprecated ? "true" : "false");
            }

            json += "}";
        }
    }
    json += "]";
    return json;
}

std::string DapWalletInterface::getWalletStatus(const fs::path &file)
{
    unsigned int res = 0;
    std::string parentPath = file.parent_path().string();
    const char *a_wallet_path = parentPath.c_str();
    std::string fileName = file.filename().string();
    const char *l_file_name = fileName.c_str();
    dap_chain_wallet_t *l_wallet = dap_chain_wallet_open(l_file_name, a_wallet_path, &res);
    std::string result;
    if(l_wallet)
    {
        if(l_wallet->flags & DAP_WALLET$M_FL_ACTIVE)
        {
            result = WalletStatusValues::ACTIVE_KEY;
        }
    }
    else
    {
        if(res == 4 || res == 11)
        {
            result = WalletStatusValues::NON_ACTIVE_KEY;
        }
        else if(res != 0)
        {
            result = WalletStatusValues::INVALID_KEY;
        }
    }
    dap_chain_wallet_close(l_wallet);
    return result;
}

std::string DapWalletInterface::getWalletAddress(const std::string &walletName, const std::string &walletPath, const std::string &networkName, unsigned int &res)
{
    std::string fileName = walletName + ".dwallet";
    const char *a_wallet_path = walletPath.c_str();
    const char *l_file_name = fileName.c_str();
    dap_chain_wallet_t *l_wallet = dap_chain_wallet_open(l_file_name, a_wallet_path, &res);
    std::string result;
    if(l_wallet)
    {
        auto it = NETWORKS_ID.find(networkName);
        uint64_t netId = (it != NETWORKS_ID.end()) ? it->second : 0;
        dap_chain_net_id_t l_net_id = {.uint64 = netId};
        dap_chain_addr_t *l_addr = dap_chain_wallet_get_addr(l_wallet, l_net_id);
        result = std::string(dap_chain_addr_to_str_static(l_addr));
    }
    dap_chain_wallet_close(l_wallet);
    return result;
}

std::pair<bool, std::string> DapWalletInterface::createWallet(const std::string &walletName, const std::string &walletPath, const std::string &signature, const std::string &hash, const std::string &password)
{
    std::string signatureType = signature;

    std::vector<std::string> signList = splitString(signature, " ");
    // Remove empty entries
    signList.erase(std::remove_if(signList.begin(), signList.end(),
        [](const std::string &s) { return s.empty(); }), signList.end());

    if(signList.size() > 1)
        signatureType = signList[0];

    const char *s_wallet_name = walletName.c_str();
    const char *s_wallet_path = walletPath.c_str();
    const char *s_wallet_hash = hash.c_str();
    const char *s_wallet_sign_type = signatureType.c_str();
    const char *s_wallet_password = NULL;

    if(!password.empty())
        s_wallet_password = password.c_str();

    dap_sign_type_t l_sig_type = dap_sign_type_from_str(s_wallet_sign_type);
    dap_chain_wallet_t *l_wallet = NULL;

    if(l_sig_type.type == SIG_TYPE_NULL)
    {
        dapError() << "Invalid signature type '" << s_wallet_sign_type << "', you can use the following:" << dap_sign_get_str_recommended_types();
        return std::make_pair(false, std::string("Invalid signature type"));
    }

    if(dap_sign_type_is_deprecated(l_sig_type))
    {
        if(hash.empty())
        {
            dapError() << "Tesla, picnic, bliss algorithms is not supported, please, use another variant:" << dap_sign_get_str_recommended_types();
            return std::make_pair(false, std::string("Tesla, picnic, bliss algorithms is not supported"));
        }
    }

    // Check wallet directory accessibility before attempting creation
    if(!fs::exists(walletPath) || !fs::is_directory(walletPath))
    {
        dapWarning() << "Wallet directory does not exist:" << walletPath;
        return std::make_pair(false, std::string("The wallet directory was not found at path: ") + walletPath +
            ". Verify the application is installed correctly or check the configuration.");
    }
    if(access(s_wallet_path, W_OK) != 0)
    {
        dapWarning() << "No write permission for wallet directory:" << walletPath;
        return std::make_pair(false, std::string("Permission denied: unable to write to the wallet directory ") + walletPath +
            ". Check the directory permissions or run the application with appropriate access rights.");
    }

    // Check if this is a multi-signature request
    if(l_sig_type.type == SIG_TYPE_MULTI_CHAINED)
    {
        if(signList.size() < 2)
        {
            dapError() << "For multi-signature wallet, at least 2 signature types must be specified";
            return std::make_pair(false, std::string("For multi-signature wallet, at least 2 signature types must be specified"));
        }

        // Validate each signature type
        dap_sign_type_t l_types[signList.size()];
        size_t l_count_signs = 0;

        for(const std::string &sigStr : signList)
        {
            // Trim whitespace
            std::string trimmed = sigStr;
            size_t first = trimmed.find_first_not_of(" \t");
            if(first != std::string::npos)
            {
                size_t last = trimmed.find_last_not_of(" \t");
                trimmed = trimmed.substr(first, last - first + 1);
            }

            l_types[l_count_signs] = dap_sign_type_from_str(trimmed.c_str());
            if(l_types[l_count_signs].type == SIG_TYPE_NULL)
            {
                dapError() << "Invalid signature type '" << trimmed << "', you can use the following:" << dap_sign_get_str_recommended_types();
                return std::make_pair(false, std::string("Invalid signature type: ") + trimmed);
            }

            if(dap_sign_type_is_deprecated(l_types[l_count_signs]))
            {
                if(hash.empty())
                {
                    dapError() << "Tesla, picnic, bliss algorithms is not supported, please, use another variant:" << dap_sign_get_str_recommended_types();
                    return std::make_pair(false, std::string("Deprecated algorithm not supported: ") + trimmed);
                }
            }

            l_count_signs++;
        }

        // Process seed if provided
        uint8_t *l_seed = NULL;
        size_t l_seed_size = 0;

        if(!hash.empty())
        {
            char l_seed_hash_str[DAP_CHAIN_HASH_FAST_STR_SIZE];
            size_t l_restore_str_size = 0;

            char *l_hash_str = (char *)s_wallet_hash;
            dap_strncpy(l_seed_hash_str, l_hash_str, DAP_CHAIN_HASH_FAST_STR_SIZE);
            l_restore_str_size = dap_strlen(l_seed_hash_str);

            if(l_restore_str_size > 3 && !dap_strncmp(l_seed_hash_str, "0x", 2) && (!dap_is_hex_string(l_seed_hash_str + 2, l_restore_str_size - 2)))
            {
                l_seed_size = (l_restore_str_size - 2) / 2;
                l_seed = DAP_NEW_Z_SIZE(uint8_t, l_seed_size + 1);
                if(!l_seed)
                {
                    dapError() << "Memory allocation error.";
                    return std::make_pair(false, std::string("Memory allocation error."));
                }
                dap_hex2bin(l_seed, l_seed_hash_str + 2, l_restore_str_size - 2);
            }
            else
            {
                dapError() << "Restored hash is invalid or too short, wallet is not created. Please use -seed 0x<hex_value>";
                return std::make_pair(false, std::string("Restored hash is invalid or too short, wallet is not created. Please use -seed 0x<hex_value>"));
            }
        }

        // Create multi-signature wallet
        l_wallet = dap_chain_wallet_create_with_seed_multi(s_wallet_name, s_wallet_path,
                                                           l_types, l_count_signs,
                                                           l_seed, l_seed_size, s_wallet_password);

        if(l_seed)
        {
            DAP_DELETE(l_seed);
        }
    }
    else
    {
        // Original single signature logic
        uint8_t *l_seed = NULL;
        size_t l_seed_size = 0;
        char l_seed_hash_str[DAP_CHAIN_HASH_FAST_STR_SIZE];
        size_t l_restore_str_size = 0;

        char *l_hash_str = (char *)s_wallet_hash;
        dap_strncpy(l_seed_hash_str, l_hash_str, DAP_CHAIN_HASH_FAST_STR_SIZE);
        l_restore_str_size = dap_strlen(l_seed_hash_str);

        if(l_restore_str_size > 3 && !dap_strncmp(l_seed_hash_str, "0x", 2) && (!dap_is_hex_string(l_seed_hash_str + 2, l_restore_str_size - 2)))
        {
            l_seed_size = (l_restore_str_size - 2) / 2;
            l_seed = DAP_NEW_Z_SIZE(uint8_t, l_seed_size + 1);
            if(!l_seed)
            {
                dapError() << "Memory allocation error.";
                return std::make_pair(false, std::string("Memory allocation error."));
            }
            dap_hex2bin(l_seed, l_seed_hash_str + 2, l_restore_str_size - 2);
        }
        else
        {
            dapError() << "Restored hash is invalid or too short, wallet is not created. Please use -seed 0x<hex_value>";
            return std::make_pair(false, std::string("Restored hash is invalid or too short, wallet is not created. Please use -seed 0x<hex_value>"));
        }

        if(!l_seed)
            l_wallet = dap_chain_wallet_create(s_wallet_name, s_wallet_path, l_sig_type, s_wallet_password);
        else
            l_wallet = dap_chain_wallet_create_with_seed(s_wallet_name, s_wallet_path, l_sig_type, l_seed, l_seed_size, s_wallet_password);
    }

    if(l_wallet)
    {
        dapInfo() << "Wallet" << walletName << "has been created.";
        dap_chain_wallet_close(l_wallet);
        return std::make_pair(true, walletName);
    }

    // Provide specific error messages based on failure reason
    int savedErrno = errno;
    if(!fs::exists(walletPath) || !fs::is_directory(walletPath))
    {
        dapWarning() << "Failed to create wallet: directory does not exist:" << walletPath;
        return std::make_pair(false, std::string("The wallet directory was not found at path: ") + walletPath +
            ". Verify the application is installed correctly or check the configuration.");
    }
    if(access(s_wallet_path, W_OK) != 0)
    {
        dapWarning() << "Failed to create wallet: no write permission for directory:" << walletPath;
        return std::make_pair(false, std::string("Permission denied: unable to write to the wallet directory ") + walletPath +
            ". Check the directory permissions or run the application with appropriate access rights.");
    }
    if(savedErrno != 0)
    {
        std::string errMsg = strerror(savedErrno);
        dapWarning() << "Failed to create wallet" << walletName << ":" << errMsg;
        return std::make_pair(false, std::string("Failed to create wallet: ") + errMsg);
    }

    dapError() << "Failed to create a wallet." << walletName;
    return std::make_pair(false, std::string("Failed to create a wallet."));
}

std::string DapWalletInterface::activateOrDeactivateWallet(const std::string &walletName, const std::string &walletPath, const std::string &command, const std::string &ttl, const std::string &password)
{
    const char *s_wallet_name = walletName.c_str();
    const char *s_wallet_path = walletPath.c_str();
    const char *s_wallet_password = NULL;
    uint16_t s_wallet_ttl = 60;

    if(!password.empty())
    {
        s_wallet_password = password.c_str();
    }

    if(!ttl.empty())
    {
        s_wallet_ttl = static_cast<uint16_t>(std::stoi(ttl));
    }

    int res = 0;
    std::string resStr;

    if(command == "activate")
    {
        res = dap_chain_wallet_activate(s_wallet_name, strlen(s_wallet_name), s_wallet_path, s_wallet_password, strlen(s_wallet_password), s_wallet_ttl);
    }
    else
    {
        res = dap_chain_wallet_deactivate(s_wallet_name, strlen(s_wallet_name));
    }

    switch(res)
    {
    case -22:
        resStr = "Error.";
        break;
    case -16:
        resStr = "Error. Wallet has been activated, do deactivation first";
        break;
    case -11:
        resStr = "Error. Invalid password";
        break;
    case -101:
        resStr = "Error. Can't activate unprotected wallet";
        break;
    case -2:
        resStr = "Error. Wallet not found";
        break;
    case 0:
        resStr = (command == "activate") ? "activated" : "deactivated";
        break;
    default:
        break;
    }

    return resStr;
}

bool DapWalletInterface::addPasswordWallet(const std::string &walletPath, const std::string &walletName, const std::string &password)
{
    if(walletPath.empty() || walletName.empty() || password.empty())
    {
        dapError() << "[addPasswordWallet] there is not enough data to add a password.";
        return false;
    }

    std::string fullPath = getFullWalletPath(walletPath, walletName);
    const char *s_wallet_path = fullPath.c_str();
    const char *s_wallet_password = password.c_str();

    dap_chain_wallet_t *s_wallet = dap_chain_wallet_open_file(s_wallet_path, NULL, NULL);
    if(!s_wallet)
    {
        dapError() << "[addPasswordWallet] Can't open wallet" << s_wallet_path;
        return false;
    }
    bool resultStatus = false;
    if(!dap_chain_wallet_save(s_wallet, s_wallet_password))
    {
        resultStatus = true;
    }

    dap_chain_wallet_close(s_wallet);
    return resultStatus;
}

bool DapWalletInterface::removePasswordWallet(const std::string &walletPath, const std::string &walletName, const std::string &password)
{
    if(walletPath.empty() || walletName.empty() || password.empty())
    {
        dapError() << "[removePasswordWallet] there is not enough data to add a password.";
        return false;
    }

    std::string fullPath = getFullWalletPath(walletPath, walletName);
    const char *s_wallet_path = fullPath.c_str();
    const char *s_wallet_password = password.c_str();

    dap_chain_wallet_t *s_wallet = dap_chain_wallet_open_file(s_wallet_path, s_wallet_password, NULL);
    if(!s_wallet)
    {
        dapError() << "[removePasswordWallet] Can't open wallet" << s_wallet_path;
        return false;
    }
    bool resultStatus = false;
    if(!dap_chain_wallet_save(s_wallet, NULL))
    {
        resultStatus = true;
    }

    dap_chain_wallet_close(s_wallet);
    return resultStatus;
}

dap_enc_key_t *DapWalletInterface::getWalletKey(const std::string &walletName, const std::string &walletPath)
{
    dap_enc_key_t *s_key = NULL;

    dap_chain_wallet_t *l_wallet = dap_chain_wallet_open(walletName.c_str(), walletPath.c_str(), NULL);
    if(!l_wallet)
    {
        dapError() << "Can't open wallet" << walletName << "path:" << walletPath;
        return s_key;
    }

    s_key = dap_chain_wallet_get_key(l_wallet, 0);
    dap_chain_wallet_close(l_wallet);

    return s_key;
}

std::string DapWalletInterface::getFullWalletPath(const std::string &path, const std::string &walletName)
{
    return path + "/" + walletName + ".dwallet";
}

std::string DapWalletInterface::getWalletPublicKeyHash(const std::string &walletName, const std::string &walletPath)
{
    // Try to open wallet without password first
    unsigned int res = 0;
    dap_chain_wallet_t *l_wallet = dap_chain_wallet_open(walletName.c_str(), walletPath.c_str(), &res);
    std::string result;

    if(l_wallet)
    {
        // Wallet opened successfully - extract public key hash
        dap_hash_fast_t l_pkey_hash = {0};
        if(dap_chain_wallet_get_pkey_hash(l_wallet, &l_pkey_hash) == 0)
        {
            // Convert hash to hex string with 0x prefix
            char *l_hash_str = dap_chain_hash_fast_to_str_new(&l_pkey_hash);
            if(l_hash_str)
            {
                result = std::string(l_hash_str);
                DAP_DELETE(l_hash_str);
            }
        }
        else
        {
            dapError() << "Failed to get public key hash from wallet" << walletName;
        }
        dap_chain_wallet_close(l_wallet);
    }
    else
    {
        // Wallet failed to open - check if it's because of password protection
        std::string fullPath = walletPath + "/" + walletName + ".dwallet";

        if(fs::exists(fullPath))
        {
            // File exists but couldn't open - likely password protected
            dapWarning() << "Wallet" << walletName << "is password protected, skipping public key extraction";
        }
        else
        {
            if(res != 0)
            {
                dapError() << "Cannot open wallet" << walletName << "at path" << walletPath << "- error code:" << res;
            }
            else
            {
                dapError() << "Wallet file not found:" << fullPath;
            }
        }
    }

    return result;
}

std::string DapWalletInterface::getWalletPublicKeyStr(const std::string &walletName, const std::string &walletPath, const std::string &format)
{
    // Try to open wallet without password first
    unsigned int res = 0;
    dap_chain_wallet_t *l_wallet = dap_chain_wallet_open(walletName.c_str(), walletPath.c_str(), &res);
    std::string result;

    if(l_wallet)
    {
        // Wallet opened successfully - extract public key string
        char *l_pkey_str = dap_chain_wallet_get_pkey_str(l_wallet, format.c_str());
        if(l_pkey_str)
        {
            result = std::string(l_pkey_str);
            DAP_DELETE(l_pkey_str);
            dapInfo() << "Successfully extracted public key string from wallet" << walletName;
        }
        else
        {
            dapError() << "Failed to get public key string from wallet" << walletName;
        }
        dap_chain_wallet_close(l_wallet);
    }
    else
    {
        // Wallet failed to open - check if it's because of password protection
        std::string fullPath = walletPath + "/" + walletName + ".dwallet";

        if(fs::exists(fullPath))
        {
            dapWarning() << "Wallet" << walletName << "is password protected, skipping public key extraction";
        }
        else
        {
            if(res != 0)
            {
                dapError() << "Cannot open wallet" << walletName << "at path" << walletPath << "- error code:" << res;
            }
            else
            {
                dapError() << "Wallet file not found:" << fullPath;
            }
        }
    }

    return result;
}

std::string DapWalletInterface::getPublicKeyHashFromAddress(const std::string &address)
{
    dap_chain_addr_t *l_addr = dap_chain_addr_from_str(address.c_str());
    if(!l_addr)
    {
        dapError() << "Cannot parse address" << address;
        return std::string();
    }

    // Extract public key hash from address
    dap_hash_fast_t l_pkey_hash;
    memcpy(&l_pkey_hash, &l_addr->data.hash, sizeof(dap_hash_fast_t));

    // Convert hash to hex string with 0x prefix
    char *l_hash_str = dap_chain_hash_fast_to_str_new(&l_pkey_hash);
    std::string result;
    if(l_hash_str)
    {
        std::string hashStr(l_hash_str);
        result = (hashStr.find("0x") == 0) ? hashStr : ("0x" + hashStr);
        DAP_DELETE(l_hash_str);
    }

    DAP_DELETE(l_addr);

    return result;
}

std::string DapWalletInterface::getNetworkIdFromAddress(const std::string &address)
{
    const char *l_addr_str = address.c_str();

    dap_chain_addr_t *l_addr = dap_chain_addr_from_str(l_addr_str);
    if(!l_addr)
    {
        return std::string();
    }

    dap_chain_net_id_t l_net_id = l_addr->net_id;

    // Convert to hex string with 0x prefix
    char buf[32];
    snprintf(buf, sizeof(buf), "0x%016llX", (unsigned long long)l_net_id.uint64);

    DAP_DELETE(l_addr);

    return std::string(buf);
}

std::string DapWalletInterface::getWalletSigns(const fs::path &file)
{
    std::string result;

    unsigned int res = 0;
    std::string parentPath = file.parent_path().string();
    const char *a_wallet_path = parentPath.c_str();
    std::string fileName = file.filename().string();
    const char *l_file_name = fileName.c_str();
    dap_chain_wallet_t *l_wallet = dap_chain_wallet_open(l_file_name, a_wallet_path, &res);
    if(!l_wallet)
    {
        return result;
    }

    size_t certs_count = dap_chain_wallet_get_certs_number(l_wallet);
    if(certs_count > 0)
    {
        if(certs_count == 1)
        {
            dap_enc_key_t *enc_key = dap_chain_wallet_get_key(l_wallet, 0);
            if(enc_key)
            {
                const char *sign_str = dap_sign_type_to_str(dap_sign_type_from_key_type(enc_key->type));
                if(sign_str)
                    result = sign_str;
            }
        }
        else
        {
            std::string signs;
            for(size_t i = 0; i < certs_count; i++)
            {
                dap_enc_key_t *enc_key = dap_chain_wallet_get_key(l_wallet, (uint32_t)i);
                if(enc_key)
                {
                    const char *sign_str = dap_sign_type_to_str(dap_sign_type_from_key_type(enc_key->type));
                    if(sign_str)
                    {
                        signs += sign_str;
                        if((i + 1) != certs_count)
                            signs += ", ";
                    }
                }
            }
            result = signs;
        }
    }

    dap_chain_wallet_close(l_wallet);
    return result;
}

bool DapWalletInterface::isSignDeprecated(const std::string &signature)
{
    if(signature.empty())
    {
        return false;
    }
    dap_sign_type_t sig = dap_sign_type_from_str(signature.c_str());
    return dap_sign_type_is_deprecated(sig);
}

bool DapWalletInterface::removeFileIfExists(const fs::path &filePath)
{
    std::error_code ec;
    if(!fs::exists(filePath, ec))
    {
        log_it(L_DEBUG, "File not found (skipping): %s", filePath.c_str());
        return true;
    }
    if(fs::remove(filePath, ec))
    {
        log_it(L_INFO, "Removed: %s", filePath.c_str());
        return true;
    }
    log_it(L_WARNING, "Failed to remove: %s, error: %s", filePath.c_str(), ec.message().c_str());
    return false;
}

bool DapWalletInterface::deleteWallet(const QString &walletPath, const QString &walletName)
{
    if(walletPath.isEmpty() || walletName.isEmpty())
    {
        qWarning() << "[deleteWallet] Invalid parameters: walletPath or walletName is empty";
        return false;
    }

    std::string stdWalletName = walletName.toStdString();
    std::string stdWalletPath = walletPath.toStdString();

    // Close wallet via SDK first (if it's open)
    unsigned int res = 0;
    dap_chain_wallet_t *l_wallet = dap_chain_wallet_open(stdWalletName.c_str(), stdWalletPath.c_str(), &res);
    if(l_wallet)
    {
        qInfo() << "[deleteWallet] Closing wallet" << walletName << "via SDK before deletion";
        dap_chain_wallet_close(l_wallet);
    }
    else
    {
        qDebug() << "[deleteWallet] Wallet" << walletName << "is not open or password protected (code:" << res << "), proceeding with file deletion";
    }

    // Check if directory exists
    fs::path dirPath(stdWalletPath);
    if(!fs::exists(dirPath) || !fs::is_directory(dirPath))
    {
        qWarning() << "[deleteWallet] Directory not found:" << walletPath;
        return false;
    }

    // Remove the main wallet file: {path}/{name}.dwallet
    fs::path walletFile = dirPath / (stdWalletName + ".dwallet");
    bool success = removeFileIfExists(walletFile);

    return success;
}
