#ifndef DAPWALLETINTERFACE_H
#define DAPWALLETINTERFACE_H

#include <QJsonArray>
#include <QString>
#include <QDebug>
#include <QMap>
#include <QMultiMap>
#include <QJsonObject>
#include <string>

#include "CellframeNode.h"
#include "Helpers/CommandKeys.h"
#include "dap_chain_wallet.h"
#include "DapFs.h"

namespace fs = dap_fs;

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

    // Returns wallet signature type(s) as comma-separated string
    static std::string getWalletSigns(const fs::path &file);

    // Returns true if signature type is deprecated
    static bool isSignDeprecated(const std::string &signature);

    // Delete wallet: closes via SDK first, then removes .dwallet and backup files
    static bool deleteWallet(const QString &walletPath, const QString &walletName);

private:
    // Remove a single file if it exists; logs the result and returns true on success
    static bool removeFileIfExists(const fs::path &filePath);

protected:
    static QString getFullWalletPath(const QString &path, const QString &walletName);

    static const QMap<QString, uint64_t> NETWORKS_ID;
};

#endif // DAPWALLETINTERFACE_H
