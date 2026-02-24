#include "DapLogCpp/DapLog.h"

static const char* logLevelStr(enum dap_log_level level)
{
    switch(level)
    {
    case L_DEBUG:    return " [DBG] ";
    case L_INFO:     return " [INF] ";
    case L_NOTICE:   return " [ * ] ";
    case L_MSG:      return " [MSG] ";
    case L_DAP:      return " [DAP] ";
    case L_WARNING:  return " [WRN] ";
    case L_ATT:      return " [ATT] ";
    case L_ERROR:    return " [ERR] ";
    case L_CRITICAL: return " [ ! ] ";
    default:         return " [???] ";
    }
}

DapLogMessage::DapLogMessage(enum dap_log_level level, const char* tag,
                             const char* func, int line)
    : m_level(level)
    , m_tag(tag)
    , m_func(func)
    , m_line(line)
{
}

DapLogMessage::DapLogMessage(DapLogMessage&& other) noexcept
    : m_buffer(std::move(other.m_buffer))
    , m_level(other.m_level)
    , m_tag(other.m_tag)
    , m_func(other.m_func)
    , m_line(other.m_line)
    , m_addSpace(other.m_addSpace)
    , m_firstItem(other.m_firstItem)
    , m_flushed(other.m_flushed)
{
    other.m_flushed = true;
}

DapLogMessage::~DapLogMessage()
{
    if(!m_flushed && !m_buffer.empty())
    {
        if(m_func)
            _log_it(m_level, "%s[%s] %s():%d; %s", logLevelStr(m_level), m_tag, m_func, m_line, m_buffer.c_str());
        else
            _log_it(m_level, "%s[%s] %s", logLevelStr(m_level), m_tag, m_buffer.c_str());
        fflush(stdout);
    }
}

void DapLogMessage::putSpace()
{
    if(m_addSpace && !m_firstItem)
        m_buffer += ' ';
    m_firstItem = false;
}

DapLogMessage& DapLogMessage::nospace()
{
    m_addSpace = false;
    return *this;
}

DapLogMessage& DapLogMessage::space()
{
    m_addSpace = true;
    m_buffer += ' ';
    return *this;
}

DapLogMessage& DapLogMessage::operator<<(const char* val)
{
    putSpace();
    m_buffer += val ? val : "(null)";
    return *this;
}

DapLogMessage& DapLogMessage::operator<<(const std::string& val)
{
    putSpace();
    m_buffer += val;
    return *this;
}

DapLogMessage& DapLogMessage::operator<<(char val)
{
    putSpace();
    m_buffer += val;
    return *this;
}

DapLogMessage& DapLogMessage::operator<<(bool val)
{
    putSpace();
    m_buffer += val ? "true" : "false";
    return *this;
}

DapLogMessage& DapLogMessage::operator<<(short val)
{
    putSpace();
    m_buffer += std::to_string(val);
    return *this;
}

DapLogMessage& DapLogMessage::operator<<(unsigned short val)
{
    putSpace();
    m_buffer += std::to_string(val);
    return *this;
}

DapLogMessage& DapLogMessage::operator<<(int val)
{
    putSpace();
    m_buffer += std::to_string(val);
    return *this;
}

DapLogMessage& DapLogMessage::operator<<(unsigned int val)
{
    putSpace();
    m_buffer += std::to_string(val);
    return *this;
}

DapLogMessage& DapLogMessage::operator<<(long val)
{
    putSpace();
    m_buffer += std::to_string(val);
    return *this;
}

DapLogMessage& DapLogMessage::operator<<(unsigned long val)
{
    putSpace();
    m_buffer += std::to_string(val);
    return *this;
}

DapLogMessage& DapLogMessage::operator<<(long long val)
{
    putSpace();
    m_buffer += std::to_string(val);
    return *this;
}

DapLogMessage& DapLogMessage::operator<<(unsigned long long val)
{
    putSpace();
    m_buffer += std::to_string(val);
    return *this;
}

DapLogMessage& DapLogMessage::operator<<(float val)
{
    putSpace();
    m_buffer += std::to_string(val);
    return *this;
}

DapLogMessage& DapLogMessage::operator<<(double val)
{
    putSpace();
    m_buffer += std::to_string(val);
    return *this;
}

DapLogMessage& DapLogMessage::operator<<(const void* val)
{
    putSpace();
    char buf[32];
    snprintf(buf, sizeof(buf), "0x%p", val);
    m_buffer += buf;
    return *this;
}
