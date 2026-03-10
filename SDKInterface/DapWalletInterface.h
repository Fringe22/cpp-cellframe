#ifndef DAPWALLETINTERFACE_H
#define DAPWALLETINTERFACE_H

#include <string>
#include <map>
#include <vector>
#include <utility>

#include "dap_chain_wallet.h"
#include "DapFs.h"

namespace fs = dap_fs;

// Local constants for JSON keys
namespace WalletJsonKeys
{
    inline const std::string NAME = "name";
    inline const std::string PATH = "path";
    inline const std::string STATUS = "status";
}

// Local constants for wallet status values
namespace WalletStatusValues
{
    inline const std::string NON_ACTIVE_KEY = "non-Active";
    inline const std::string ACTIVE_KEY = "Active";
    inline const std::string INVALID_KEY = "Invalid";
}

class DapWalletInterface
{
public:
    DapWalletInterface() = default;

    /**
     * @brief Get wallet list as serialized JSON array string
     * Each element: {"name":"...", "path":"...", "status":"...", "publicKeyHash":"...", "signs":"...", "signDeprecated":true/false}
     */
    static std::string getWalletList(const std::vector<std::string> &pathList);
    static std::string getWalletStatus(const fs::path &file);
    static std::string getWalletAddress(const std::string &walletName, const std::string &walletPath, const std::string &networkName, unsigned int &res);

    static std::pair<bool, std::string> createWallet(const std::string &walletName, const std::string &walletPath, const std::string &signature, const std::string &hash = "", const std::string &password = "");
    static std::string activateOrDeactivateWallet(const std::string &walletName, const std::string &walletPath, const std::string &command, const std::string &ttl = "60", const std::string &password = "");
    static bool addPasswordWallet(const std::string &walletPath, const std::string &walletName, const std::string &password = "");
    static bool removePasswordWallet(const std::string &walletPath, const std::string &walletName, const std::string &password = "");

    static dap_enc_key_t *getWalletKey(const std::string &walletName, const std::string &walletPath);

    // Public key extraction methods
    static std::string getWalletPublicKeyHash(const std::string &walletName, const std::string &walletPath);
    static std::string getWalletPublicKeyStr(const std::string &walletName, const std::string &walletPath, const std::string &format = "hex");
    static std::string getPublicKeyHashFromAddress(const std::string &address);

    // Get network ID from wallet address
    static std::string getNetworkIdFromAddress(const std::string &address);

    // Returns wallet signature type(s) as comma-separated string
    static std::string getWalletSigns(const fs::path &file);

    // Returns true if signature type is deprecated
    static bool isSignDeprecated(const std::string &signature);

    // Delete wallet: closes via SDK first, then removes .dwallet and backup files
    static bool deleteWallet(const std::string &walletPath, const std::string &walletName);

private:
    // Remove a single file if it exists; logs the result and returns true on success
    static bool removeFileIfExists(const fs::path &filePath);

protected:
    static std::string getFullWalletPath(const std::string &path, const std::string &walletName);

    static const std::map<std::string, uint64_t> NETWORKS_ID;
};

#endif // DAPWALLETINTERFACE_H
