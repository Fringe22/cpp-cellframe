#include "DapWalletInterface.h"
#include "dap_sign.h"
#include <cerrno>
#include <cstring>
#include <unistd.h>

extern "C" {
#include "dap_common.h"
}

#undef LOG_TAG
#define LOG_TAG "DapWalletInterface"

const QMap<QString, uint64_t> DapWalletInterface::NETWORKS_ID = {{QString("Backbone"), 0x0404202200000000}, {QString("KelVPN"), 0x1807202300000000}, {QString("mileena"), 0x000000000000cccc}, {QString("raiden"), 0x000000000000bbbb}, {QString("riemann"), 0x000000000000dddd}, {QString("subzero"), 0x000000000000acca}};

QJsonArray DapWalletInterface::getWalletList(const QStringList &pathList)
{
    auto getWalletList = [](const std::string &path) -> QMap<QString, fs::path>
    {
        QMap<QString, fs::path> result;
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
                result.insert(fileName.c_str(), file);
            }
        }
        return result;
    };

    QJsonArray walletsArray;
    for(const QString &path : pathList)
    {
        QMap<QString, fs::path> pathMap = getWalletList(path.toStdString());
        for(const auto &key : pathMap.keys())
        {
            QJsonObject walletObj;
            walletObj.insert(Dap::JsonKeys::NAME, key);
            std::string parentPath = pathMap[key].parent_path().string();
            walletObj.insert(Dap::JsonKeys::PATH, QString::fromStdString(parentPath));
            QString status = getWalletStatus(pathMap[key]);
            if(status == Dap::WalletStatus::INVALID_KEY)
            {
                qWarning() << QString("Wallet %1 has a problem. Status: %2").arg(key).arg(status);
                continue;
            }
            walletObj.insert(Dap::JsonKeys::STATUS, status);

            // Add public key hash
            if(QString publicKeyHash = getWalletPublicKeyHash(key, QString::fromStdString(parentPath));
                !publicKeyHash.isEmpty())
            {
                walletObj.insert("publicKeyHash", publicKeyHash);
            }

            if(QString signs = QString::fromStdString(getWalletSigns(pathMap[key])); !signs.isEmpty())
            {
                walletObj.insert(Dap::JsonKeys::SIGNS, signs);
                bool deprecated = DapWalletInterface::isSignDeprecated(signs.toStdString());
                walletObj.insert(Dap::JsonKeys::SIGN_DEPRICATED, deprecated);
            }

            walletsArray.append(walletObj);
        }
    }
    return walletsArray;
}

QString DapWalletInterface::getWalletStatus(const fs::path &file)
{
    unsigned int res = 0;
    std::string parentPath = file.parent_path().string();
    const char *a_wallet_path = parentPath.c_str();
    std::string fileName = file.filename().string();
    const char *l_file_name = fileName.c_str();
    dap_chain_wallet_t *l_wallet = dap_chain_wallet_open(l_file_name, a_wallet_path, &res);
    QString result;
    if(l_wallet)
    {
        if(l_wallet->flags & DAP_WALLET$M_FL_ACTIVE)
        {
            result = Dap::WalletStatus::ACTIVE_KEY;
        }
    }
    else
    {
        if(res == 4 || res == 11)
        {
            result = Dap::WalletStatus::NON_ACTIVE_KEY;
        }
        else if(res != 0)
        {
            result = Dap::WalletStatus::INVALID_KEY;
        }
    }
    dap_chain_wallet_close(l_wallet);
    return result;
}

QString DapWalletInterface::getWalletAddress(const QString &walletName, const QString &walletPath, const QString &networkName, unsigned int &res)
{

    QString fileName = walletName + ".dwallet";
    std::string stdWalletPath = walletPath.toStdString();
    const char *a_wallet_path = stdWalletPath.c_str();
    std::string stdWalletFile = fileName.toStdString();
    const char *l_file_name = stdWalletFile.c_str();
    dap_chain_wallet_t *l_wallet = dap_chain_wallet_open(l_file_name, a_wallet_path, &res);
    QString result;
    if(l_wallet)
    {
        dap_chain_net_id_t l_net_id = {.uint64 = NETWORKS_ID.value(networkName)};
        dap_chain_addr_t *l_addr = dap_chain_wallet_get_addr(l_wallet, l_net_id);
        std::string l_addr_str(dap_chain_addr_to_str_static(l_addr));
        result = QString(l_addr_str.c_str());
    }
    dap_chain_wallet_close(l_wallet);
    return result;
}

QPair<bool, QString> DapWalletInterface::createWallet(const QString &walletName, const QString &walletPath, const QString &signature, const QString &hash, const QString &password)
{
    // Example
    //     DapWalletInterface::createWallet("testWalletMan", "/opt/cellframe-dashboard/data/wallet", "sig_dil", "0x489cd5dbc708c7e541de4d7cd91ce6d0f1613573b7fc5b40d3942ccb9555cf35");
    /// hash - sha256
    std::string std_string_walletName = walletName.toStdString();
    std::string std_string_walletPath = walletPath.toStdString();
    std::string std_string_hash = hash.toStdString();
    std::string std_string_password = password.toStdString();
    std::string std_string_signature_type = signature.toStdString();

    QStringList signList = signature.split(" ", Qt::SkipEmptyParts);
    if(signList.count() > 1)
        std_string_signature_type = signList.first().toStdString();

    const char *s_wallet_name = std_string_walletName.c_str();
    const char *s_wallet_path = std_string_walletPath.c_str();
    const char *s_wallet_hash = std_string_hash.c_str();
    const char *s_wallet_sign_type = std_string_signature_type.c_str();
    const char *s_wallet_password = NULL;

    if(!password.isEmpty())
        s_wallet_password = std_string_password.c_str();

    dap_sign_type_t l_sig_type = dap_sign_type_from_str(s_wallet_sign_type);
    dap_chain_wallet_t *l_wallet = NULL;

    if(l_sig_type.type == SIG_TYPE_NULL)
    {
        qWarning() << "Invalid signature type '%s'" << s_wallet_sign_type << " , you can use the following: " << dap_sign_get_str_recommended_types();
        return qMakePair(false, QString("Invalid signature type"));
    }

    if(dap_sign_type_is_deprecated(l_sig_type))
    {
        if(std_string_hash.empty())
        {
            qWarning() << "Tesla, picnic, bliss algorithms is not supported, please, use another variant: " << dap_sign_get_str_recommended_types();
            return qMakePair(false, QString("Tesla, picnic, bliss algorithms is not supported"));
        }
    }

    // Check wallet directory accessibility before attempting creation
    {
        if(!fs::exists(std_string_walletPath) || !fs::is_directory(std_string_walletPath))
        {
            qWarning() << "Wallet directory does not exist: " << walletPath;
            return qMakePair(false, QString("The wallet directory was not found at path: %1. "
                "Verify the application is installed correctly or check the configuration.").arg(walletPath));
        }
        if(access(s_wallet_path, W_OK) != 0)
        {
            qWarning() << "No write permission for wallet directory: " << walletPath;
            return qMakePair(false, QString("Permission denied: unable to write to the wallet directory %1. "
                "Check the directory permissions or run the application with appropriate access rights.").arg(walletPath));
        }
    }

    // Check if this is a multi-signature request
    if(l_sig_type.type == SIG_TYPE_MULTI_CHAINED)
    {
        if(signList.size() < 2)
        {
            qWarning() << "For multi-signature wallet, at least 2 signature types must be specified";
            return qMakePair(false, QString("For multi-signature wallet, at least 2 signature types must be specified"));
        }

        // Validate each signature type
        dap_sign_type_t l_types[signList.size()];
        size_t l_count_signs = 0;

        for(const QString &sigStr : signList)
        {
            std::string std_sig_str = sigStr.trimmed().toStdString();
            const char *sig_c_str = std_sig_str.c_str();

            l_types[l_count_signs] = dap_sign_type_from_str(sig_c_str);
            if(l_types[l_count_signs].type == SIG_TYPE_NULL)
            {
                qWarning() << "Invalid signature type '" << sig_c_str << "', you can use the following:" << dap_sign_get_str_recommended_types();
                return qMakePair(false, QString("Invalid signature type: %1").arg(sigStr));
            }

            if(dap_sign_type_is_deprecated(l_types[l_count_signs]))
            {
                if(std_string_hash.empty())
                {
                    qWarning() << "Tesla, picnic, bliss algorithms is not supported, please, use another variant:" << dap_sign_get_str_recommended_types();
                    return qMakePair(false, QString("Deprecated algorithm not supported: %1").arg(sigStr));
                }
            }

            l_count_signs++;
        }

        // Process seed if provided
        uint8_t *l_seed = NULL;
        size_t l_seed_size = 0;

        if(!hash.isEmpty())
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
                    qWarning() << "Memory allocation error.";
                    return qMakePair(false, QString("Memory allocation error."));
                }
                dap_hex2bin(l_seed, l_seed_hash_str + 2, l_restore_str_size - 2);
            }
            else
            {
                qWarning() << "Restored hash is invalid or too short, wallet is not created. Please use -seed 0x<hex_value>";
                return qMakePair(false, QString("Restored hash is invalid or too short, wallet is not created. Please use -seed 0x<hex_value>"));
            }
        }
        // If hash is empty, l_seed remains NULL and l_seed_size remains 0
        // This is correct for SDK - it will generate random keys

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
                qWarning() << "Memory allocation error.";
                return qMakePair(false, QString("Memory allocation error."));
            }
            dap_hex2bin(l_seed, l_seed_hash_str + 2, l_restore_str_size - 2);
        }
        else
        {
            qWarning() << "Restored hash is invalid or too short, wallet is not created. Please use -seed 0x<hex_value>";
            return qMakePair(false, QString("Restored hash is invalid or too short, wallet is not created. Please use -seed 0x<hex_value>"));
        }

        if(!l_seed)
            l_wallet = dap_chain_wallet_create(s_wallet_name, s_wallet_path, l_sig_type, s_wallet_password);
        else
            l_wallet = dap_chain_wallet_create_with_seed(s_wallet_name, s_wallet_path, l_sig_type, l_seed, l_seed_size, s_wallet_password);
    }

    if(l_wallet)
    {
        qInfo() << "Wallet " << walletName << " has been created.";
        dap_chain_wallet_close(l_wallet);
        return qMakePair(true, walletName);
    }

    // Provide specific error messages based on failure reason
    {
        int savedErrno = errno;
        if(!fs::exists(std_string_walletPath) || !fs::is_directory(std_string_walletPath))
        {
            qWarning() << "Failed to create wallet: directory does not exist: " << walletPath;
            return qMakePair(false, QString("The wallet directory was not found at path: %1. "
                "Verify the application is installed correctly or check the configuration.").arg(walletPath));
        }
        if(access(s_wallet_path, W_OK) != 0)
        {
            qWarning() << "Failed to create wallet: no write permission for directory: " << walletPath;
            return qMakePair(false, QString("Permission denied: unable to write to the wallet directory %1. "
                "Check the directory permissions or run the application with appropriate access rights.").arg(walletPath));
        }
        if(savedErrno != 0)
        {
            QString errMsg = QString(strerror(savedErrno));
            qWarning() << "Failed to create wallet " << walletName << ": " << errMsg;
            return qMakePair(false, QString("Failed to create wallet: %1").arg(errMsg));
        }
    }

    qWarning() << "Failed to create a wallet. " << walletName;
    return qMakePair(false, QString("Failed to create a wallet."));
}

QVariant DapWalletInterface::activateOrDeactivateWallet(const QString &walletName, const QString &walletPath, const QString &command, const QString &ttl, const QString &password)
{
    std::string std_string_walletName = walletName.toStdString();
    std::string std_string_walletPath = walletPath.toStdString();
    std::string std_string_password = password.toStdString();

    const char *s_wallet_name = std_string_walletName.c_str();
    const char *s_wallet_path = std_string_walletPath.c_str();
    const char *s_wallet_password = NULL;
    uint16_t s_wallet_ttl = 60;

    if(!password.isEmpty())
    {
        s_wallet_password = std_string_password.c_str();
    }

    if(!ttl.isEmpty())
    {
        s_wallet_ttl = ttl.toUInt();
    }

    int res = 0;
    QString resStr = "";

    if(command == "activate")
    {
        res = dap_chain_wallet_activate(s_wallet_name, strlen(s_wallet_name), s_wallet_path, s_wallet_password, strlen(s_wallet_password), s_wallet_ttl);
    }
    else
    {
        res = dap_chain_wallet_deactivate(s_wallet_name, strlen(s_wallet_name));
    }

    switch (res)
    {
    case -22: // Error
    {
        resStr = "Error.";
        break;
    }
    case -16: // Wallet has been activated, do deactivation first
    {
        resStr = "Error. Wallet has been activated, do deactivation first";
        break;
    }
    case -11: // Invalid password
    {
        resStr = "Error. Invalid password";
        break;
    }
    case -101: // Can't activate unprotected wallet
    {
        resStr = "Error. Can't activate unprotected wallet";
        break;
    }
    case -2: // No such file or directory
    {
        resStr = "Error. Wallet not found";
        break;
    }
    case 0: // Success
    {
        resStr = command == "activate" ? "activated" : "deactivated";
        break;
    }
    default:
        break;
    }

    return resStr;
}

bool DapWalletInterface::addPasswordWallet(const QString &walletPath, const QString &walletName, const QString &password)
{
    if(walletPath.isEmpty() || walletName.isEmpty() || password.isEmpty())
    {
        qWarning() << "[addPasswordWallet] there is not enough data to add a password.";
        return false;
    }

    std::string stdWalletPath = getFullWalletPath(walletPath, walletName).toStdString();
    const char *s_wallet_path = stdWalletPath.c_str();
    std::string stdWalletPass = password.toStdString();
    const char *s_wallet_password = stdWalletPass.c_str();

    dap_chain_wallet_t *s_wallet = dap_chain_wallet_open_file(s_wallet_path, NULL, NULL);
    if(!s_wallet)
    {
        qWarning() << "[addPasswordWallet] Can't open wallet " << s_wallet_path;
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

bool DapWalletInterface::removePasswordWallet(const QString &walletPath, const QString &walletName, const QString &password)
{
    if(walletPath.isEmpty() || walletName.isEmpty() || password.isEmpty())
    {
        qWarning() << "[removePasswordWallet] there is not enough data to add a password.";
        return false;
    }

    std::string stdWalletPath = getFullWalletPath(walletPath, walletName).toStdString();
    const char *s_wallet_path = stdWalletPath.c_str();
    std::string stdWalletPass = password.toStdString();
    const char *s_wallet_password = stdWalletPass.c_str();

    dap_chain_wallet_t *s_wallet = dap_chain_wallet_open_file(s_wallet_path, s_wallet_password, NULL);
    if(!s_wallet)
    {
        qWarning() << "[removePasswordWallet] Can't open wallet " << s_wallet_path;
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

dap_enc_key_t *DapWalletInterface::getWalletKey(const QString &walletName, const QString &walletPath)
{
    std::string wNameString = walletName.toUtf8().constData();
    const char *wNameChar = wNameString.c_str();

    std::string wPathString = walletPath.toUtf8().constData();
    const char *wPathChar = wPathString.c_str();

    dap_enc_key_t *s_key = NULL;

    dap_chain_wallet_t *l_wallet = dap_chain_wallet_open(wNameChar, wPathChar, NULL);
    if(!l_wallet)
    {
        qWarning() << "Can't open wallet " << walletName << "\tpath: " << walletPath;
        return s_key;
    }

    s_key = dap_chain_wallet_get_key(l_wallet, 0);
    dap_chain_wallet_close(l_wallet);

    return s_key;
}

QString DapWalletInterface::getFullWalletPath(const QString &path, const QString &walletName)
{
    return QString("%1/%2.dwallet").arg(path, walletName);
}

QString DapWalletInterface::getWalletPublicKeyHash(const QString &walletName, const QString &walletPath)
{
    QString fileName = walletName + ".dwallet";
    std::string stdWalletPath = walletPath.toStdString();
    const char *a_wallet_path = stdWalletPath.c_str();
    std::string stdWalletName = walletName.toStdString();
    const char *l_wallet_name = stdWalletName.c_str();

    // Try to open wallet without password first
    unsigned int res = 0;
    dap_chain_wallet_t *l_wallet = dap_chain_wallet_open(l_wallet_name, a_wallet_path, &res);
    QString result;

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
                result = QString(l_hash_str);
                DAP_DELETE(l_hash_str);
            }
        }
        else
        {
            qWarning() << "Failed to get public key hash from wallet" << walletName;
        }
        dap_chain_wallet_close(l_wallet);
    }
    else
    {
        // Wallet failed to open - check if it's because of password protection
        QString fullPath = QString("%1/%2.dwallet").arg(walletPath, walletName);
        QFileInfo fileInfo(fullPath);

        if(fileInfo.exists())
        {
            // File exists but couldn't open - likely password protected
            qDebug() << "Wallet" << walletName << "is password protected, skipping public key extraction";
        }
        else
        {
            // File doesn't exist or other error
            if(res != 0)
            {
                qWarning() << "Cannot open wallet" << walletName << "at path" << walletPath << "- error code:" << res;
            }
            else
            {
                qWarning() << "Wallet file not found:" << fullPath;
            }
        }
    }

    return result;
}

QString DapWalletInterface::getWalletPublicKeyStr(const QString &walletName, const QString &walletPath, const QString &format)
{
    QString fileName = walletName + ".dwallet";
    std::string stdWalletPath = walletPath.toStdString();
    const char *a_wallet_path = stdWalletPath.c_str();
    std::string stdWalletName = walletName.toStdString();
    const char *l_wallet_name = stdWalletName.c_str();
    std::string stdFormat = format.toStdString();
    const char *l_format = stdFormat.c_str();

    // Try to open wallet without password first
    unsigned int res = 0;
    dap_chain_wallet_t *l_wallet = dap_chain_wallet_open(l_wallet_name, a_wallet_path, &res);
    QString result;

    if(l_wallet)
    {
        // Wallet opened successfully - extract public key string
        char *l_pkey_str = dap_chain_wallet_get_pkey_str(l_wallet, l_format);
        if(l_pkey_str)
        {
            result = QString(l_pkey_str);
            DAP_DELETE(l_pkey_str);
            qDebug() << "Successfully extracted public key string from wallet" << walletName;
        }
        else
        {
            qWarning() << "Failed to get public key string from wallet" << walletName;
        }
        dap_chain_wallet_close(l_wallet);
    }
    else
    {
        // Wallet failed to open - check if it's because of password protection
        QString fullPath = QString("%1/%2.dwallet").arg(walletPath, walletName);
        QFileInfo fileInfo(fullPath);

        if(fileInfo.exists())
        {
            // File exists but couldn't open - likely password protected
            qDebug() << "Wallet" << walletName << "is password protected, skipping public key extraction";
        }
        else
        {
            // File doesn't exist or other error
            if(res != 0)
            {
                qWarning() << "Cannot open wallet" << walletName << "at path" << walletPath << "- error code:" << res;
            }
            else
            {
                qWarning() << "Wallet file not found:" << fullPath;
            }
        }
    }

    return result;
}

QString DapWalletInterface::getPublicKeyHashFromAddress(const QString &address)
{
    std::string stdAddress = address.toStdString();
    const char *l_addr_str = stdAddress.c_str();

    // Parse address
    dap_chain_addr_t *l_addr = dap_chain_addr_from_str(l_addr_str);
    if(!l_addr)
    {
        qWarning() << "Cannot parse address" << address;
        return QString();
    }

    // Extract public key hash from address
    dap_hash_fast_t l_pkey_hash;
    memcpy(&l_pkey_hash, &l_addr->data.hash, sizeof(dap_hash_fast_t));

    // Convert hash to hex string with 0x prefix
    char *l_hash_str = dap_chain_hash_fast_to_str_new(&l_pkey_hash);
    QString result;
    if(l_hash_str)
    {
        QString hashStr = QString(l_hash_str);
        result = hashStr.startsWith("0x") ? hashStr : QString("0x%1").arg(hashStr);
        DAP_DELETE(l_hash_str);
    }

    // Clean up
    DAP_DELETE(l_addr);

    return result;
}

std::string DapWalletInterface::getWalletSigns(const fs::path &file)
{
    std::string result;

    // Open wallet by path, same approach as getWalletStatus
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

    // Use public SDK API to get number of certs and their key types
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
            // Build comma-separated list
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
