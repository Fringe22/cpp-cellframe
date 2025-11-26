#include "CellframeNodeFsBasedImpl.h"

#include <iostream>

#include <filesystem>
#include <stdlib.h>
#include <regex>
#include <sstream>
#include <memory>

#ifndef Q_OS_IOS
#include <QProcess>
#endif

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include "CellframeNodeHttpClient.h"

namespace fs = dap_fs;

namespace cellframe_node
{
    template <typename InIt>
    QStringList fromStdStringContainer(InIt begin_it, InIt end_it)
    {
        QStringList output;

        for (auto it = begin_it; it != end_it; ++it)
            output << QString::fromStdString(*it);
        return output;
    }

    const char *whitespace_chars = " \t\n\r\f\v";

    // trim from end of string (right)
    inline std::string &rtrim(std::string &s, const char *t = whitespace_chars)
    {
        s.erase(s.find_last_not_of(t) + 1);
        return s;
    }

    // trim from beginning of string (left)
    inline std::string &ltrim(std::string &s, const char *t = whitespace_chars)
    {
        s.erase(0, s.find_first_not_of(t));
        return s;
    }

    // trim from both ends of string (right then left)
    inline std::string &trim(std::string &s, const char *t = whitespace_chars)
    {
        return ltrim(rtrim(s, t), t);
    }

    std::vector<std::string> tokenize(const std::string &str, const std::regex re)
    {
        std::regex_token_iterator it{str.begin(), str.end(), re, -1};
        std::vector<std::string> tokenized{it, {}};

        tokenized.erase(
            std::remove_if(tokenized.begin(),
                           tokenized.end(),
                           [](std::string const &s)
                           {
                               return s.size() == 0;
                           }),
            tokenized.end());

        return tokenized;
    }

    enum ETokenizeBy
    {
        LINES,
        SPACES,
        SYM_EQUAL,
        SYM_COMMA_SPACES,
        SYM_COLON,
    };

    std::map<ETokenizeBy, std::regex> RE_TOKENIZE_MAP = {
        {LINES, std::regex("(?:\\r?\\n)")},
        {SPACES, std::regex("\\s+")},
        {SYM_EQUAL, std::regex("=")},
        {SYM_COMMA_SPACES, std::regex(",\\s+")},
        {SYM_COLON, std::regex(":")},
    };

    std::vector<std::string> tokenize_by_space(const std::string &str)
    {
        std::vector<std::string> result;
        std::string token;
        std::vector<std::string> commaGroup;
        bool inQuotes = false;

        auto flushGroup = [&]() {
            if (!commaGroup.empty())
            {
                if (commaGroup.size() == 1)
                    result.push_back(commaGroup[0]);
                else
                {
                    std::string joined = commaGroup[0];
                    for (size_t i = 1; i < commaGroup.size(); ++i)
                        joined += "," + commaGroup[i];
                    result.push_back(joined);
                }
                commaGroup.clear();
            }
        };

        for (size_t i = 0; i < str.size(); ++i)
        {
            char c = str[i];

            if (c == '"')
            {
                inQuotes = !inQuotes;
                continue;
            }

            if (inQuotes)
            {
                token += c;
                continue;
            }

            if (c == ',')
            {
                if (!token.empty())
                {
                    commaGroup.push_back(token);
                    token.clear();
                }
                continue;
            }

            if (std::isspace(c))
            {
                if (!token.empty())
                {
                    commaGroup.push_back(token);
                    token.clear();
                }
                flushGroup();
                continue;
            }

            token += c;
        }

        if (!token.empty())
        {
            commaGroup.push_back(token);
        }
        flushGroup();

        return result;
    }

    std::vector<std::string> tokenize_by(const std::string &str, ETokenizeBy by)
    {
        if(by == SPACES)
        {
            return tokenize_by_space(str);
        }
        return tokenize(str, RE_TOKENIZE_MAP[by]);
    }

    std::string join(const std::vector<std::string> &strings, const std::string &delimeter)
    {
        return std::accumulate(
            std::next(strings.begin()),
            strings.end(),
            strings[0],
            [&delimeter](std::string a, std::string b)
            {
                return a + delimeter + b;
            });
    }

    std::string callShellCommandForStdout(std::string bin, std::vector<std::string> params)
    {
    #ifndef Q_OS_IOS
        QProcess process;
        process.setProgram(QString::fromStdString(bin));
        process.setArguments(fromStdStringContainer(params.begin(), params.end()));
        process.start();

        if (!process.waitForFinished(180000))
            qWarning() << "Shell command timeout. Error:" << process.errorString() << "Code:" << process.error();

        QByteArray res = process.readAllStandardOutput();
        return std::string(res.data(), res.size());
    #endif
        return "";
    }

    std::string callNodeRPCCommand(std::vector<std::string> params,
                                   const std::string uri,
                                   bool is_unix_socket,
                                   const std::string auth_key)
    {
        QString method_name = QString::fromStdString(params[0]);
        static int cmd_id = 0;

        QJsonObject request_obj;
        request_obj["method"] = method_name;
        request_obj["params"] = [&params]()
        {QJsonArray jsonobj = {QString::fromStdString(join(params, ";"))}; return jsonobj; }();
        request_obj["id"] = cmd_id;
        request_obj["version"] = "2";

        std::string response = CellframeNodeHttpClient::postJson(uri, request_obj, is_unix_socket);
        cmd_id++;

        return response;
    }

    std::string callNodeNewRPCCommand(QVariantMap params,
                                      const std::string uri,
                                      bool is_unix_socket,
                                      const std::string auth_key)
    {
        static int cmd_id = 0;

        QJsonObject request_obj;
        request_obj["method"] = params.value("method").toString();
        request_obj["arguments"] = QJsonDocument::fromJson(params.value("arguments").toByteArray()).object();
        request_obj["id"] = cmd_id;
        request_obj["version"] = "2";

        if (!params.value("subcommand").isNull())
        {
            QStringList subcommands = params.value("subcommand").toString().split(",");
            if (subcommands.length() > 1)
            {
                QJsonArray arrSubcommands;
                for (const auto &item : subcommands)
                {
                    arrSubcommands.append(item);
                }
                request_obj["subcommand"] = arrSubcommands;
            }
            else
            {
                request_obj["subcommand"] = params.value("subcommand").toString();
            }
        }

        std::string response = CellframeNodeHttpClient::postJson(uri, request_obj, is_unix_socket);
        cmd_id++;

        return response;
    }

    bool CellframeNodeFsBasedImpl::nodeInstalled() const
    {
        if (m_remoteNode)
            return true;

        // three main binaries
        if (fs::exists(node_bin_path) &&
            fs::exists(node_config_path) &&
            fs::exists(node_tool_path))
        {
            return true;
        }

        return false;
    }

    CellframeNodeFsBasedImpl::CellframeNodeFsBasedImpl()
        : ICellframeNode()
    {
    }

    void CellframeNodeFsBasedImpl::configure(const fs::path &node_bin_path,
                                             const fs::path &node_cli_path,
                                             const fs::path &node_config_path,
                                             const fs::path &node_tool_path,
                                             const fs::path &node_maincfg_relative_path,
                                             const fs::path &node_wallet_path)

    {
        this->node_bin_path = node_bin_path;
        this->node_cli_path = node_cli_path;
        this->node_config_path = node_config_path;
        this->node_tool_path = node_tool_path;
        this->node_maincfg_relative_path = node_maincfg_relative_path;
        this->wallet_path = node_wallet_path;
    }

    void CellframeNodeFsBasedImpl::setNodeRpcAddress(const std::string &addr)
    {
        m_node_rpc_addr = addr;
    }

    /*
        call cellframe-node -version and parse responce
    */
    CellframeNodeVersion CellframeNodeFsBasedImpl::nodeVersion() const
    {
        if (!nodeInstalled())
            return CellframeNodeVersion();

        std::string version_stdout;

        if (!m_remoteNode)
        {
            version_stdout = callShellCommandForStdout(node_bin_path.generic_string(), {"-version"});
        }
        else
        {
            std::string cmd = "version";
            std::string addr = m_node_rpc_addr;
            version_stdout = callNodeRPCCommand(tokenize_by(cmd, SPACES), addr, false, "");
            return {"", version_stdout, "", ""}; // todo
        }

        // node version output is "Name, Ver, Build ts, git hash"
        // split by ", "
        std::vector<std::string> version_params = tokenize_by(version_stdout, SYM_COMMA_SPACES);
        if (version_params.size() < 4)
        {
            return {"", "", "", ""};
        }
        return {version_params[0], version_params[1], version_params[2], version_params[3]};
    }

    /*
        call "cellframe-node-config service status" and parse responce
    */
    bool CellframeNodeFsBasedImpl::nodeServiceLoaded() const
    {
        if (m_remoteNode)
            return true;
        if (!nodeInstalled())
            return false;

        std::string service_stdout = callShellCommandForStdout(node_config_path.generic_string(), {"-e", "service", "status"});

        for (const auto &line : tokenize_by(service_stdout, LINES))
        {
            if (line.find("service:") == std::string::npos)
                continue;
            if (line.find("enabled") != std::string::npos)
                return true;
            else
                return false;
        }
        return false;
    }

    /*
        call "cellframe-node-config service status" and parse responce
    */
    bool CellframeNodeFsBasedImpl::nodeRunning() const
    {
        if (m_remoteNode)
            return true;
        if (!nodeInstalled())
            return "";

        std::string service_stdout = callShellCommandForStdout(node_config_path.generic_string(), {"-e", "service", "status"});

        for (const auto &line : tokenize_by(service_stdout, LINES))
        {
            if (line.find("process:") == std::string::npos)
                continue;
            if (line.find("running") != std::string::npos)
                return true;
            else
                return false;
        }
        return false;
    }

    /*
        call "cellframe-node-config net_list" and parse responce
    */
    std::vector<CellframeNodeNetwork> CellframeNodeFsBasedImpl::networks() const
    {
        if (!nodeInstalled())
            return std::vector<CellframeNodeNetwork>();

        std::string service_stdout = callShellCommandForStdout(node_config_path.generic_string(), {"-e", "net_list"});

        // parse output format : name: netname state: on|off
        std::vector<CellframeNodeNetwork> result;
        for (const auto &line : tokenize_by(service_stdout, LINES))
        {
            auto re = std::regex("name:\\s+(\\w+)\\s+state:(\\w+)");
            std::smatch matches;
            if (!std::regex_search(line, matches, re))
                continue;
            if (matches.size() != 3)
                continue; // fist is full, second is name, third is value
            result.push_back({matches[1], matches[2] == "on" ? true : false});
        }
        return result;
    }

    /*
        get configuration value from node
    */
    std::string CellframeNodeFsBasedImpl::configValue(const std::string &config,
                                                      const std::string &group,
                                                      const std::string &param) const // get configured network list
    {
        if (m_remoteNode)
            return "";
        if (!nodeInstalled())
            return "";

        std::string config_stdout = callShellCommandForStdout(node_config_path.generic_string(), {"-e", "config", config, group, param, "get"});
        auto res = tokenize_by(config_stdout, SYM_EQUAL);
        std::string ret = res.size() > 1 ? res[1] : "";
        trim(ret);
        return ret;
    }

    /*
        set configuration value in node
     */
    std::string CellframeNodeFsBasedImpl::setConfigValue(const std::string &config,
                                                         const std::string &group,
                                                         const std::string &param,
                                                         const std::string &value) const // set value in config
    {
        if (m_remoteNode)
            return "";
        if (!nodeInstalled())
            return "";

        std::string config_stdout = callShellCommandForStdout(node_config_path.generic_string(), {"-e", "config", config, group, param, "ensure", value});
        auto res = tokenize_by(config_stdout, SYM_EQUAL);
        std::string ret = res.size() > 1 ? res[1] : "";
        trim(ret);
        return ret;
    }

    /*
        parse configuration array for first element
    */
    std::string get_first_from_config_array(const std::string array, bool *found = nullptr)
    {
        auto re = std::regex("\\[([^,]+),?\\]"); // get first address from array
        std::smatch matches;
        if (!std::regex_search(array, matches, re))
        {
            if (found)
                *found = false;
            return "";
        } // bad configuration
        if (found)
            *found = true;

        return matches[1];
    }

    /*
        ask configuration for RPC address (tcp or local)
    */
    std::string get_node_rpc_address(ICellframeNode *node, fs::path node_maincfg_relative_path, bool *is_unix_socket)
    {
        std::string node_rpc_addr;

        std::string listen_address = node->configValue("cellframe-node", "cli-server", "listen-address");
        std::string listen_path = node->configValue("cellframe-node", "cli-server", "listen-path");
        bool parsed = false;

        // IMPORTANT: HttpClient only supports TCP connections, not Unix sockets
        // Always prefer TCP (listen-address) over Unix socket (listen-path) for HTTP clients
        if (!listen_address.empty())
        {
            std::string path = get_first_from_config_array(listen_address, &parsed);
            if (!parsed)
            {
                return "";
            }
            node_rpc_addr = "http://" + path;
            *is_unix_socket = false;
        }
        else if (!listen_path.empty())
        {
            // Fallback to Unix socket only if no TCP address available
            std::string path = get_first_from_config_array(listen_path, &parsed);
            if (!parsed)
            {
                return "";
            }
            node_rpc_addr = fs::weakly_canonical(fs::path(node_maincfg_relative_path / path)).generic_string();
            *is_unix_socket = true;
            qWarning() << "get_node_rpc_address: WARNING - Using Unix socket but HttpClient doesn't support it! addr =" << QString::fromStdString(node_rpc_addr);
        }
        else
        {
            return "";
        }

        return node_rpc_addr;
    }

    /*
        cli command
    */
    std::string CellframeNodeFsBasedImpl::nodeCommand(const std::string &cmd, bool jsonrpc)
    {
        if (!nodeInstalled())
            return "";
        if (!nodeRunning())
            return "";

        if (!jsonrpc)
        {
            std::string cli_stdout = callShellCommandForStdout(node_cli_path.generic_string(), tokenize_by(cmd, SPACES));
            //        std::cout << "===== Node CLI command result: " << cli_stdout <<  std::endl;
            return cli_stdout;
        }
        else
        {
            bool is_unix_socket = false;
            std::string addr = m_node_rpc_addr.empty() ? get_node_rpc_address(this, node_maincfg_relative_path, &is_unix_socket)
                                                       : m_node_rpc_addr;
            std::string rpc_out = callNodeRPCCommand(tokenize_by(cmd, SPACES), addr, is_unix_socket, "");
            //        std::cout << "===== Node RPC-CLI command: "<<cmd<<"\n result: " << rpc_out <<  std::endl;
            return rpc_out;
        }
        return "";
    }

    std::string CellframeNodeFsBasedImpl::nodeCommand_MAP(const QVariantMap &cmd_map)
    {
        if (!nodeInstalled())
            return "";
        if (!nodeRunning())
            return "";

        bool is_unix_socket = false;
        std::string addr = m_node_rpc_addr.empty() ? get_node_rpc_address(this, node_maincfg_relative_path, &is_unix_socket)
                                                   : m_node_rpc_addr;
        std::string rpc_out = callNodeNewRPCCommand(cmd_map, addr, is_unix_socket, "");
        //        std::cout << "===== Node RPC-CLI command: "<<cmd<<"\n result: " << rpc_out <<  std::endl;
        return rpc_out;
    }

    /*
        tool command
    */
    std::string CellframeNodeFsBasedImpl::toolCommand(const std::string &cmd)
    {
        if (m_remoteNode)
            return "";
        if (!nodeInstalled())
            return "";
        // std::cout << "===== toolCommand. CMD: " << cmd << std::endl;
        return callShellCommandForStdout(node_tool_path.generic_string(), tokenize_by(cmd, SPACES));
    }

    /*
        config command
    */
    std::string CellframeNodeFsBasedImpl::configCommand(const std::string &cmd)
    {
        if (m_remoteNode)
            return "";
        if (!nodeInstalled())
            return "";
        // std::cout << "===== configCommand. CMD: " << cmd << std::endl;
        return callShellCommandForStdout(node_config_path.generic_string(), tokenize_by(cmd, SPACES));
    }

    /*
        enabled node service (autostart)
    */
    bool CellframeNodeFsBasedImpl::nodeServiceLoad()
    {
        if (m_remoteNode)
            return true;
        std::string service_stdout = callShellCommandForStdout(node_config_path.generic_string(), {"-e", "service", "enable"});
        return service_stdout.find("enabled") != std::string::npos;
    }

    /*
        disable node service
    */
    bool CellframeNodeFsBasedImpl::nodeServiceUnload()
    {
        if (m_remoteNode)
            return false;
        std::string service_stdout = callShellCommandForStdout(node_config_path.generic_string(), {"-e", "service", "disable"});
        return service_stdout.find("disabled") != std::string::npos;
    }

    /*
        run node
    */
    bool CellframeNodeFsBasedImpl::nodeProcessStart()
    {
        if (m_remoteNode)
            return true;
        std::string service_stdout = callShellCommandForStdout(node_config_path.generic_string(), {"-e", "service", "start"});
        return service_stdout.find("started") != std::string::npos;
    }

    /*
        stop node
    */
    bool CellframeNodeFsBasedImpl::nodeProcessStop()
    {
        if (m_remoteNode)
            return false;
        std::string service_stdout = callShellCommandForStdout(node_config_path.generic_string(), {"-e", "service", "stop"});
        return service_stdout.find("stoped") != std::string::npos;
    }

    /*
        reques a notification channel object to recieve notify events
    */
    std::shared_ptr<notify::CellframeNotificationChannel> CellframeNodeFsBasedImpl::openNotificationChannel()
    {

        std::string listen_address = this->configValue("cellframe-node", "notify_server", "listen_address");
        std::string listen_path = this->configValue("cellframe-node", "notify_server", "listen_path");

        bool is_unix_socket = listen_path.empty() ? false : true;
        std::string raw_addr_string = listen_path.empty() ? listen_address : listen_path;

        bool parsed = false;
        int port = 0;
        std::string addr_string = get_first_from_config_array(raw_addr_string, &parsed);
        if (!parsed)
        {
            qDebug() << "Notify: Bad configuration: listen-address";
            return nullptr;
        }
        std::string node_notification_addr = tokenize_by(addr_string, SYM_COLON)[0];

        if (!is_unix_socket) // get port
            port = atoi(tokenize_by(addr_string, SYM_COLON)[1].c_str());
        else // get canonical path to notify pipe
            node_notification_addr = fs::weakly_canonical(fs::path(node_maincfg_relative_path / node_notification_addr)).generic_string();

        qDebug()<<"NOTIFICATION CONNECT DATA: " << node_notification_addr.c_str() << " : " << port;

        if (is_unix_socket)
            return std::shared_ptr<notify::CellframeNotificationChannel>(new notify::NotificationChannelLocalSocketImpl(node_notification_addr));

        return std::shared_ptr<notify::CellframeNotificationChannel>(new notify::NotificationChannelTcpSocketImpl(node_notification_addr, port));
    }

} // namespace
