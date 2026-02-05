#ifndef DAPWALLETINTERFACE_H
#define DAPWALLETINTERFACE_H

#include <QJsonArray>
#include <QString>
#include <QDebug>
#include <QMap>
#include <QMultiMap>
#include <QJsonObject>
#include <string>

// #include "CellframeNode.h"
// #include "CommandKeys.h"
#include "dap_chain_wallet.h"
#include "DapFs.h"

namespace fs = dap_fs;

// Local constants to replace Dap::JsonKeys dependency
namespace WalletJsonKeys
{
    inline const QString NAME = "name";
    inline const QString PATH = "path";
    inline const QString STATUS = "status";
}

// Local constants to replace Dap::WalletStatus dependency
namespace WalletStatusValues
{
    inline const QString NON_ACTIVE_KEY = "non-Active";
    inline const QString ACTIVE_KEY = "Active";
    inline const QString INVALID_KEY = "Invalid";
}

class DapWalletInterface
{
public:
    DapWalletInterface() = default;

    static QJsonArray getWalletList(const QStringList &pathList);
    static QString getWalletStatus(const fs::path &file);
    static QString getWalletAddress(const QString &walletName, const QString &walletPath, const QString &networkName, unsigned int &res);

    static QPair<bool, QString> createWallet(const QString &walletName, const QString &walletPath, const QString &signature, const QString &hash = "", const QString &password = "");
    static QVariant activateOrDeactivateWallet(const QString &walletName, const QString &walletPath, const QString &command, const QString &ttl = "60", const QString &password = "");
    static bool addPasswordWallet(const QString &walletPath, const QString &walletName, const QString &password = "");    // TODO
    static bool removePasswordWallet(const QString &walletPath, const QString &walletName, const QString &password = ""); // TODO

    static dap_enc_key_t *getWalletKey(const QString &walletName, const QString &walletPath);

    // Public key extraction methods
    static QString getWalletPublicKeyHash(const QString &walletName, const QString &walletPath);
    static QString getWalletPublicKeyStr(const QString &walletName, const QString &walletPath, const QString &format = "hex");
    static QString getPublicKeyHashFromAddress(const QString &address);

    // Get network ID from wallet address (STL only, no Qt)
    static std::string getNetworkIdFromAddress(const std::string &address);

    // Returns wallet signature type(s) as comma-separated string
    static std::string getWalletSigns(const fs::path &file);

    // Returns true if signature type is deprecated
    static bool isSignDeprecated(const std::string &signature);

protected:
    static QString getFullWalletPath(const QString &path, const QString &walletName);

    static const QMap<QString, uint64_t> NETWORKS_ID;
};

#endif // DAPWALLETINTERFACE_H
