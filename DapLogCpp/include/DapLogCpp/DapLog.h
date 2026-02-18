#pragma once

#include <string>
#include <cstdint>
#include <cstdio>

#ifdef __cplusplus
extern "C" {
#endif
#include "dap_common.h"
#ifdef __cplusplus
}
#endif

/**
 * @brief Stream-based logging wrapper over Cellframe SDK log_it
 *
 * Usage (requires LOG_TAG defined at call site):
 *   dapDebug() << "Connected to" << host << "port" << port;
 *   dapWarning() << "Timeout after" << ms << "ms";
 *
 * Auto-inserts spaces between items (like qDebug).
 * Flushes to _log_it on destruction of the temporary object.
 */
class DapLogMessage
{
public:
    DapLogMessage(enum dap_log_level level, const char* tag,
                  const char* func = nullptr, int line = 0);
    ~DapLogMessage();

    DapLogMessage(DapLogMessage&& other) noexcept;
    DapLogMessage(const DapLogMessage&) = delete;
    DapLogMessage& operator=(const DapLogMessage&) = delete;
    DapLogMessage& operator=(DapLogMessage&&) = delete;

    DapLogMessage& operator<<(const char* val);
    DapLogMessage& operator<<(const std::string& val);
    DapLogMessage& operator<<(char val);
    DapLogMessage& operator<<(bool val);
    DapLogMessage& operator<<(short val);
    DapLogMessage& operator<<(unsigned short val);
    DapLogMessage& operator<<(int val);
    DapLogMessage& operator<<(unsigned int val);
    DapLogMessage& operator<<(long val);
    DapLogMessage& operator<<(unsigned long val);
    DapLogMessage& operator<<(long long val);
    DapLogMessage& operator<<(unsigned long long val);
    DapLogMessage& operator<<(float val);
    DapLogMessage& operator<<(double val);
    DapLogMessage& operator<<(const void* val);

    DapLogMessage& nospace();
    DapLogMessage& space();

private:
    void putSpace();

    std::string m_buffer;
    enum dap_log_level m_level;
    const char* m_tag;
    const char* m_func;
    int m_line;
    bool m_addSpace = true;
    bool m_firstItem = true;
    bool m_flushed = false;
};

#define dapDebug()    DapLogMessage(L_DEBUG,    LOG_TAG)
#define dapInfo()     DapLogMessage(L_INFO,     LOG_TAG)
#define dapNotice()   DapLogMessage(L_NOTICE,   LOG_TAG)
#define dapMessage()  DapLogMessage(L_MSG,      LOG_TAG)
#define dapWarning()  DapLogMessage(L_WARNING,  LOG_TAG)
#define dapError()    DapLogMessage(L_ERROR,    LOG_TAG)
#define dapCritical() DapLogMessage(L_CRITICAL, LOG_TAG, __FUNCTION__, __LINE__)
