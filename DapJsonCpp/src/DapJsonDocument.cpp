#include "DapJsonCpp/DapJsonDocument.h"

#include "dap_json.h"
#include "dap_json_iterator.h"

#include <cstring>
#include <cstdlib>
#include <cstdio>

// Use iterator API for reliable type detection (bypasses dap_json_get_type bugs)
static dap_json_type_t s_node_type(dap_json_t* node)
{
    dap_json_iterator_t* iter = dap_json_iterator_new(node);
    if(!iter)
        return DAP_JSON_TYPE_NULL;
    dap_json_type_t t = dap_json_iterator_type(iter);
    dap_json_iterator_free(iter);
    return t;
}

// Read primitive value via iterator (avoids dap_json_get_string allocator issues)
static DapJsonValue s_read_primitive(dap_json_t* node, dap_json_type_t type)
{
    dap_json_iterator_t* iter = dap_json_iterator_new(node);
    if(!iter)
        return DapJsonValue();

    DapJsonValue result;
    switch(type)
    {
        case DAP_JSON_TYPE_STRING:
        {
            char* s = dap_json_iterator_get_string_dup(iter);
            result = DapJsonValue(std::string(s ? s : ""));
            free(s);
            break;
        }
        case DAP_JSON_TYPE_INT:
        {
            int64_t v = 0;
            dap_json_iterator_get_int64(iter, &v);
            result = DapJsonValue(v);
            break;
        }
        case DAP_JSON_TYPE_DOUBLE:
        {
            double v = 0.0;
            dap_json_iterator_get_double(iter, &v);
            result = DapJsonValue(v);
            break;
        }
        case DAP_JSON_TYPE_BOOLEAN:
        {
            bool v = false;
            dap_json_iterator_get_bool(iter, &v);
            result = DapJsonValue(v);
            break;
        }
        default:
            break;
    }

    dap_json_iterator_free(iter);
    return result;
}

static DapJsonValue s_walk_node(dap_json_t* node);

static DapJsonArray s_walk_array(dap_json_t* node)
{
    DapJsonArray arr;
    size_t len = dap_json_array_length(node);
    for(size_t i = 0; i < len; ++i)
    {
        dap_json_t* elem = dap_json_array_get_idx(node, i);
        arr.append(s_walk_node(elem));
    }
    return arr;
}

static DapJsonObject s_walk_object(dap_json_t* node)
{
    DapJsonObject obj;
    dap_json_iterator_t* iter = dap_json_iterator_new(node);
    if(!iter)
        return obj;

    if(dap_json_iterator_type(iter) != DAP_JSON_TYPE_OBJECT)
    {
        dap_json_iterator_free(iter);
        return obj;
    }

    if(!dap_json_iterator_enter(iter))
    {
        dap_json_iterator_free(iter);
        return obj;
    }

    while(!dap_json_iterator_at_end(iter))
    {
        char* key = dap_json_iterator_get_string_dup(iter);
        if(!key)
            break;
        std::string keyStr(key);
        free(key);

        if(!dap_json_iterator_next(iter))
            break;

        dap_json_type_t vtype = dap_json_iterator_type(iter);
        DapJsonValue val;

        switch(vtype)
        {
            case DAP_JSON_TYPE_STRING:
            case DAP_JSON_TYPE_INT:
            case DAP_JSON_TYPE_DOUBLE:
            case DAP_JSON_TYPE_BOOLEAN:
            {
                // Read primitive directly from the iterator position
                char* s = nullptr;
                int64_t iv = 0;
                double dv = 0.0;
                bool bv = false;

                if(vtype == DAP_JSON_TYPE_STRING)
                {
                    s = dap_json_iterator_get_string_dup(iter);
                    val = DapJsonValue(std::string(s ? s : ""));
                    free(s);
                }
                else if(vtype == DAP_JSON_TYPE_INT)
                {
                    dap_json_iterator_get_int64(iter, &iv);
                    val = DapJsonValue(iv);
                }
                else if(vtype == DAP_JSON_TYPE_DOUBLE)
                {
                    dap_json_iterator_get_double(iter, &dv);
                    val = DapJsonValue(dv);
                }
                else
                {
                    dap_json_iterator_get_bool(iter, &bv);
                    val = DapJsonValue(bv);
                }
                break;
            }
            case DAP_JSON_TYPE_NULL:
                val = DapJsonValue();
                break;
            case DAP_JSON_TYPE_OBJECT:
            case DAP_JSON_TYPE_ARRAY:
            {
                // Look up nested container via parent to get a proper sub-wrapper
                dap_json_t* sub = nullptr;
                if(dap_json_object_get_ex(node, keyStr.c_str(), &sub) && sub)
                {
                    val = s_walk_node(sub);
                    dap_json_object_free(sub);
                }
                break;
            }
            default:
                break;
        }

        obj.insert(std::move(keyStr), std::move(val));

        if(!dap_json_iterator_skip(iter))
            break;
    }

    dap_json_iterator_free(iter);
    return obj;
}

static DapJsonValue s_walk_node(dap_json_t* node)
{
    if(!node)
        return DapJsonValue();

    dap_json_type_t type = s_node_type(node);

    switch(type)
    {
        case DAP_JSON_TYPE_STRING:
        case DAP_JSON_TYPE_INT:
        case DAP_JSON_TYPE_DOUBLE:
        case DAP_JSON_TYPE_BOOLEAN:
            return s_read_primitive(node, type);
        case DAP_JSON_TYPE_NULL:
            return DapJsonValue();
        case DAP_JSON_TYPE_ARRAY:
            return DapJsonValue(s_walk_array(node));
        case DAP_JSON_TYPE_OBJECT:
            return DapJsonValue(s_walk_object(node));
        default:
            return DapJsonValue();
    }
}

// --- Serializer (own implementation, no dap_json_to_string) ---

static void s_escape_string(std::string& out, const std::string& s)
{
    out += '"';
    for(char c : s)
    {
        switch(c)
        {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            case '\b': out += "\\b";  break;
            case '\f': out += "\\f";  break;
            default:
                if(static_cast<unsigned char>(c) < 0x20)
                {
                    char hex[8];
                    snprintf(hex, sizeof(hex), "\\u%04x", static_cast<unsigned char>(c));
                    out += hex;
                }
                else
                {
                    out += c;
                }
                break;
        }
    }
    out += '"';
}

static void s_serialize(std::string& out, const DapJsonValue& val, bool pretty, int depth);

static void s_indent(std::string& out, int depth)
{
    for(int i = 0; i < depth; ++i)
        out += "    ";
}

static void s_serialize(std::string& out, const DapJsonValue& val, bool pretty, int depth)
{
    switch(val.type())
    {
        case DapJsonValue::Null:
            out += "null";
            break;
        case DapJsonValue::Bool:
            out += val.toBool() ? "true" : "false";
            break;
        case DapJsonValue::Int:
        {
            char buf[32];
            snprintf(buf, sizeof(buf), "%lld", static_cast<long long>(val.toInt64()));
            out += buf;
            break;
        }
        case DapJsonValue::Double:
        {
            char buf[64];
            snprintf(buf, sizeof(buf), "%.17g", val.toDouble());
            out += buf;
            break;
        }
        case DapJsonValue::String:
            s_escape_string(out, val.toString());
            break;
        case DapJsonValue::Object:
        {
            DapJsonObject obj = val.toObject();
            out += '{';
            bool first = true;
            for(const auto& [k, v] : obj)
            {
                if(!first)
                    out += ',';
                first = false;
                if(pretty)
                {
                    out += '\n';
                    s_indent(out, depth + 1);
                }
                s_escape_string(out, k);
                out += ':';
                if(pretty)
                    out += ' ';
                s_serialize(out, v, pretty, depth + 1);
            }
            if(pretty && !obj.isEmpty())
            {
                out += '\n';
                s_indent(out, depth);
            }
            out += '}';
            break;
        }
        case DapJsonValue::Array:
        {
            DapJsonArray arr = val.toArray();
            out += '[';
            bool first = true;
            for(const auto& elem : arr)
            {
                if(!first)
                    out += ',';
                first = false;
                if(pretty)
                {
                    out += '\n';
                    s_indent(out, depth + 1);
                }
                s_serialize(out, elem, pretty, depth + 1);
            }
            if(pretty && !arr.isEmpty())
            {
                out += '\n';
                s_indent(out, depth);
            }
            out += ']';
            break;
        }
    }
}

// --- DapJsonDocument implementation ---

DapJsonDocument::DapJsonDocument() = default;

DapJsonDocument::DapJsonDocument(const DapJsonValue& root)
    : m_root(root)
{
}

DapJsonDocument::DapJsonDocument(DapJsonValue&& root)
    : m_root(std::move(root))
{
}

DapJsonDocument::DapJsonDocument(const DapJsonObject& obj)
    : m_root(obj)
{
}

DapJsonDocument::DapJsonDocument(const DapJsonArray& arr)
    : m_root(arr)
{
}

DapJsonDocument DapJsonDocument::fromJson(const std::string& json)
{
    return fromJson(json.c_str(), json.size());
}

DapJsonDocument DapJsonDocument::fromJson(const char* data, size_t len)
{
    DapJsonDocument doc;

    if(!data || len == 0)
    {
        doc.m_error = "Empty input";
        return doc;
    }

    dap_json_t* parsed = dap_json_parse_buffer(data, len);
    if(!parsed)
    {
        doc.m_error = "JSON parse error";
        return doc;
    }

    doc.m_root = s_walk_node(parsed);
    dap_json_object_free(parsed);
    return doc;
}

std::string DapJsonDocument::toJson(bool pretty) const
{
    std::string out;
    s_serialize(out, m_root, pretty, 0);
    return out;
}

DapJsonObject DapJsonDocument::object() const
{
    return m_root.toObject();
}

DapJsonArray DapJsonDocument::array() const
{
    return m_root.toArray();
}

DapJsonValue DapJsonDocument::root() const
{
    return m_root;
}

bool DapJsonDocument::isObject() const
{
    return m_root.isObject();
}

bool DapJsonDocument::isArray() const
{
    return m_root.isArray();
}

bool DapJsonDocument::isNull() const
{
    return m_root.isNull();
}

bool DapJsonDocument::hasError() const
{
    return !m_error.empty();
}

std::string DapJsonDocument::errorString() const
{
    return m_error;
}
