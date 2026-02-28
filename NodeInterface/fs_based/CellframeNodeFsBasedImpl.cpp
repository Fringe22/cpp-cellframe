#include "CellframeNodeFsBasedImpl.h"

#include <iostream>
#include <filesystem>
#include <stdlib.h>
#include <regex>
#include <sstream>
#include <memory>
#include <cstdio>
#include <array>
#include <numeric>

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#ifdef _WIN32
#include <windows.h>
#endif

#include "CellframeNodeHttpClient.h"
#include <DapLogCpp/DapLog.h>

#define LOG_TAG "CellframeNodeFsBased"

namespace fs = dap_fs;

namespace cellframe_node
{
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
            if(!commaGroup.empty())
            {
                if(commaGroup.size() == 1)
                    result.push_back(commaGroup[0]);
                else
                {
                    std::string joined = commaGroup[0];
                    for(size_t i = 1; i < commaGroup.size(); ++i)
                        joined += "," + commaGroup[i];
                    result.push_back(joined);
                }
                commaGroup.clear();
            }
        };

        for(size_t i = 0; i < str.size(); ++i)
        {
            char c = str[i];

            if(c == '"')
            {
                inQuotes = !inQuotes;
                continue;
            }

            if(inQuotes)
            {
                token += c;
                continue;
            }

            if(c == ',')
            {
                if(!token.empty())
                {
                    commaGroup.push_back(token);
                    token.clear();
                }
                continue;
            }

            if(std::isspace(c))
            {
                if(!token.empty())
                {
                    commaGroup.push_back(token);
                    token.clear();
                }
                flushGroup();
                continue;
            }

            token += c;
        }

        if(!token.empty())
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

    // JSON-RPC protocol version
    static const std::string JSONRPC_VERSION = "2";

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
     * @brief Run a shell command and capture stdout
     *
     * On Windows uses CreateProcess with CREATE_NO_WINDOW to avoid
     * flashing console windows and to suppress child stderr output.
     * On other platforms uses popen/pclose.
     */
    std::string callShellCommandForStdout(const std::string &bin, const std::vector<std::string> &params)
    {
#if defined(__APPLE__) && TARGET_OS_IOS
        (void)bin;
        (void)params;
        return "";
#elif defined(_WIN32)
        std::string cmd = "\"" + bin + "\"";
        for(const auto &p : params)
        {
            cmd += " \"" + p + "\"";
        }

        SECURITY_ATTRIBUTES sa;
        sa.nLength = sizeof(sa);
        sa.bInheritHandle = TRUE;
        sa.lpSecurityDescriptor = nullptr;

        HANDLE hReadPipe = nullptr;
        HANDLE hWritePipe = nullptr;
        if(!CreatePipe(&hReadPipe, &hWritePipe, &sa, 0))
        {
            dapError() << "callShellCommandForStdout: CreatePipe failed: " << GetLastError();
            return "";
        }
        SetHandleInformation(hReadPipe, HANDLE_FLAG_INHERIT, 0);

        // Redirect child stderr to NUL to suppress stray output (e.g. schtasks)
        HANDLE hNul = CreateFileA("NUL", GENERIC_WRITE, FILE_SHARE_WRITE | FILE_SHARE_READ,
                                  &sa, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);

        STARTUPINFOA si = {};
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;
        si.hStdOutput = hWritePipe;
        si.hStdError = hNul;
        si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

        PROCESS_INFORMATION pi = {};
        BOOL ok = CreateProcessA(nullptr, const_cast<char *>(cmd.c_str()),
                                 nullptr, nullptr, TRUE,
                                 CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
        CloseHandle(hWritePipe);

        if(!ok)
        {
            dapError() << "callShellCommandForStdout: CreateProcess failed: "
                       << GetLastError() << " cmd: " << cmd;
            CloseHandle(hReadPipe);
            if(hNul != INVALID_HANDLE_VALUE)
                CloseHandle(hNul);
            return "";
        }

        std::string result;
        std::array<char, 4096> buffer;
        DWORD bytesRead = 0;
        while(ReadFile(hReadPipe, buffer.data(), static_cast<DWORD>(buffer.size() - 1), &bytesRead, nullptr) && bytesRead > 0)
        {
            buffer[bytesRead] = '\0';
            result += buffer.data();
        }

        WaitForSingleObject(pi.hProcess, 5000);

        DWORD exitCode = 0;
        GetExitCodeProcess(pi.hProcess, &exitCode);
        if(exitCode != 0)
        {
            dapWarning() << "callShellCommandForStdout: Command exited with status " << exitCode;
        }

        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        CloseHandle(hReadPipe);
        if(hNul != INVALID_HANDLE_VALUE)
            CloseHandle(hNul);

        return result;
#else
        std::string cmd = "\"" + bin + "\"";
        for(const auto &p : params)
        {
            cmd += " \"" + p + "\"";
        }

        FILE *pipe = popen(cmd.c_str(), "r");
        if(!pipe)
        {
            dapError() << "callShellCommandForStdout: Failed to run command: " << cmd;
            return "";
        }

        std::string result;
        std::array<char, 4096> buffer;
        while(fgets(buffer.data(), buffer.size(), pipe) != nullptr)
        {
            result += buffer.data();
        }

        int status = pclose(pipe);
        if(status != 0)
        {
            dapWarning() << "callShellCommandForStdout: Command exited with status " << status;
        }
        return result;
#endif
    }

    /**
     * @brief Build JSON-RPC request and send via HTTP
     */
    std::string callNodeRPCCommand(std::vector<std::string> params,
                                   const std::string uri,
                                   bool is_unix_socket,
                                   const std::string auth_key)
    {
        (void)auth_key;
        std::string method_name = params[0];
        static int cmd_id = 0;

        std::string joinedParams = join(params, ";");

        // Build JSON-RPC request manually
        std::string json = "{\"method\":\"" + jsonEscape(method_name) + "\","
            "\"params\":[\"" + jsonEscape(joinedParams) + "\"],"
            "\"id\":" + std::to_string(cmd_id) + ","
            "\"version\":\"" + JSONRPC_VERSION + "\"}";

        std::string response = CellframeNodeHttpClient::postJson(uri, json, is_unix_socket);
        cmd_id++;

        return response;
    }

    /**
     * @brief Build new-style JSON-RPC request from key-value map and send via HTTP
     * Expected map keys: "method", "arguments" (raw JSON string), "subcommand" (optional, comma-separated)
     */
    std::string callNodeNewRPCCommand(const std::map<std::string, std::string> &params,
                                      const std::string uri,
                                      bool is_unix_socket,
                                      const std::string auth_key)
    {
        (void)auth_key;
        static int cmd_id = 0;

        auto getParam = [&params](const std::string &key) -> std::string
        {
            auto it = params.find(key);
            return (it != params.end()) ? it->second : std::string();
        };

        std::string method = getParam("method");
        std::string arguments = getParam("arguments");
        std::string subcommand = getParam("subcommand");

        // Build JSON-RPC request
        std::string json = "{\"method\":\"" + jsonEscape(method) + "\"";

        // Arguments is raw JSON, include as-is
        if(!arguments.empty())
        {
            json += ",\"arguments\":" + arguments;
        }

        json += ",\"id\":" + std::to_string(cmd_id);
        json += ",\"version\":\"" + JSONRPC_VERSION + "\"";

        // Handle subcommand (single or comma-separated array)
        if(!subcommand.empty())
        {
            size_t commaPos = subcommand.find(',');
            if(commaPos != std::string::npos)
            {
                // Multiple subcommands - build JSON array
                json += ",\"subcommand\":[";
                auto subs = tokenize_by(subcommand, SYM_COMMA_SPACES);
                for(size_t i = 0; i < subs.size(); ++i)
                {
                    if(i > 0) json += ",";
                    json += "\"" + jsonEscape(subs[i]) + "\"";
                }
                json += "]";
            }
            else
            {
                json += ",\"subcommand\":\"" + jsonEscape(subcommand) + "\"";
            }
        }

        json += "}";

        std::string response = CellframeNodeHttpClient::postJson(uri, json, is_unix_socket);
        cmd_id++;

        return response;
    }

    bool CellframeNodeFsBasedImpl::nodeInstalled() const
    {
        if(m_remoteNode)
            return true;

        // three main binaries
        if(fs::exists(node_bin_path) &&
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
        if(!nodeInstalled())
            return CellframeNodeVersion();

        std::string version_stdout;

        if(!m_remoteNode)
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
        if(version_params.size() < 4)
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
        if(m_remoteNode)
            return true;
        if(!nodeInstalled())
            return false;

        std::string service_stdout = callShellCommandForStdout(node_config_path.generic_string(), {"-e", "service", "status"});

        for(const auto &line : tokenize_by(service_stdout, LINES))
        {
            if(line.find("service:") == std::string::npos)
                continue;
            if(line.find("enabled") != std::string::npos)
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
        if(m_remoteNode)
            return true;
        if(!nodeInstalled())
            return false;

        std::string service_stdout = callShellCommandForStdout(node_config_path.generic_string(), {"-e", "service", "status"});

        for(const auto &line : tokenize_by(service_stdout, LINES))
        {
            if(line.find("process:") == std::string::npos)
                continue;
            if(line.find("running") != std::string::npos)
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
        if(!nodeInstalled())
            return std::vector<CellframeNodeNetwork>();

        std::string service_stdout = callShellCommandForStdout(node_config_path.generic_string(), {"-e", "net_list"});

        // parse output format : name: netname state: on|off
        std::vector<CellframeNodeNetwork> result;
        for(const auto &line : tokenize_by(service_stdout, LINES))
        {
            auto re = std::regex("name:\\s+(\\w+)\\s+state:(\\w+)");
            std::smatch matches;
            if(!std::regex_search(line, matches, re))
                continue;
            if(matches.size() != 3)
                continue; // first is full, second is name, third is value
            result.push_back({matches[1], matches[2] == "on" ? true : false});
        }
        return result;
    }

    /*
        get configuration value from node
    */
    std::string CellframeNodeFsBasedImpl::configValue(const std::string &config,
                                                      const std::string &group,
                                                      const std::string &param) const
    {
        if(m_remoteNode)
            return "";
        if(!nodeInstalled())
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
                                                         const std::string &value) const
    {
        if(m_remoteNode)
            return "";
        if(!nodeInstalled())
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
        if(!std::regex_search(array, matches, re))
        {
            if(found)
                *found = false;
            return "";
        } // bad configuration
        if(found)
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

        // HttpClient only supports TCP connections, not Unix sockets
        if(!listen_address.empty())
        {
            std::string path = get_first_from_config_array(listen_address, &parsed);
            if(!parsed)
            {
                return "";
            }
            node_rpc_addr = "http://" + path;
            *is_unix_socket = false;
        }
        else if(!listen_path.empty())
        {
            // Fallback to Unix socket only if no TCP address available
            std::string path = get_first_from_config_array(listen_path, &parsed);
            if(!parsed)
            {
                return "";
            }
            node_rpc_addr = fs::weakly_canonical(fs::path(node_maincfg_relative_path / path)).generic_string();
            *is_unix_socket = true;
            dapWarning() << "get_node_rpc_address: WARNING - Using Unix socket but HttpClient doesn't support it! addr = "
                << node_rpc_addr;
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
        if(!nodeInstalled())
            return "";
        if(!nodeRunning())
            return "";

        if(!jsonrpc)
        {
            std::string cli_stdout = callShellCommandForStdout(node_cli_path.generic_string(), tokenize_by(cmd, SPACES));
            return cli_stdout;
        }
        else
        {
            bool is_unix_socket = false;
            std::string addr = m_node_rpc_addr.empty() ? get_node_rpc_address(this, node_maincfg_relative_path, &is_unix_socket)
                                                       : m_node_rpc_addr;
            std::string rpc_out = callNodeRPCCommand(tokenize_by(cmd, SPACES), addr, is_unix_socket, "");
            return rpc_out;
        }
        return "";
    }

    std::string CellframeNodeFsBasedImpl::nodeCommand_MAP(const std::map<std::string, std::string> &cmd_map)
    {
        if(!nodeInstalled())
            return "";
        if(!nodeRunning())
            return "";

        bool is_unix_socket = false;
        std::string addr = m_node_rpc_addr.empty() ? get_node_rpc_address(this, node_maincfg_relative_path, &is_unix_socket)
                                                   : m_node_rpc_addr;
        std::string rpc_out = callNodeNewRPCCommand(cmd_map, addr, is_unix_socket, "");
        return rpc_out;
    }

    /*
        tool command
    */
    std::string CellframeNodeFsBasedImpl::toolCommand(const std::string &cmd)
    {
        if(m_remoteNode)
            return "";
        if(!nodeInstalled())
            return "";
        return callShellCommandForStdout(node_tool_path.generic_string(), tokenize_by(cmd, SPACES));
    }

    /*
        config command
    */
    std::string CellframeNodeFsBasedImpl::configCommand(const std::string &cmd)
    {
        if(m_remoteNode)
            return "";
        if(!nodeInstalled())
            return "";
        return callShellCommandForStdout(node_config_path.generic_string(), tokenize_by(cmd, SPACES));
    }

    /*
        enabled node service (autostart)
    */
    bool CellframeNodeFsBasedImpl::nodeServiceLoad()
    {
        if(m_remoteNode)
            return true;
        std::string service_stdout = callShellCommandForStdout(node_config_path.generic_string(), {"-e", "service", "enable"});
        return service_stdout.find("enabled") != std::string::npos;
    }

    /*
        disable node service
    */
    bool CellframeNodeFsBasedImpl::nodeServiceUnload()
    {
        if(m_remoteNode)
            return false;
        std::string service_stdout = callShellCommandForStdout(node_config_path.generic_string(), {"-e", "service", "disable"});
        return service_stdout.find("disabled") != std::string::npos;
    }

    /*
        run node
    */
    bool CellframeNodeFsBasedImpl::nodeProcessStart()
    {
        if(m_remoteNode)
            return true;
        std::string service_stdout = callShellCommandForStdout(node_config_path.generic_string(), {"-e", "service", "start"});
        return service_stdout.find("started") != std::string::npos;
    }

    /*
        stop node
    */
    bool CellframeNodeFsBasedImpl::nodeProcessStop()
    {
        if(m_remoteNode)
            return false;
        std::string service_stdout = callShellCommandForStdout(node_config_path.generic_string(), {"-e", "service", "stop"});
        return service_stdout.find("stoped") != std::string::npos;
    }

    /*
        request a notification channel object to receive notify events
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
        if(!parsed)
        {
            dapError() << "Notify: Bad configuration: listen-address";
            return nullptr;
        }
        std::string node_notification_addr = tokenize_by(addr_string, SYM_COLON)[0];

        if(!is_unix_socket) // get port
            port = atoi(tokenize_by(addr_string, SYM_COLON)[1].c_str());
        else // get canonical path to notify pipe
            node_notification_addr = fs::weakly_canonical(fs::path(node_maincfg_relative_path / node_notification_addr)).generic_string();

        dapDebug() << "NOTIFICATION CONNECT DATA: " << node_notification_addr << " : " << port;

        if(is_unix_socket)
            return std::shared_ptr<notify::CellframeNotificationChannel>(new notify::NotificationChannelLocalSocketImpl(node_notification_addr));

        return std::shared_ptr<notify::CellframeNotificationChannel>(new notify::NotificationChannelTcpSocketImpl(node_notification_addr, port));
    }

} // namespace
