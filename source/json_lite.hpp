#pragma once

// Tiny, dependency-free, exception-free JSON parser and serializer for UTF-8 config files.

#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

namespace vimo {

class JsonValue {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    Type type = Type::Null;
    bool boolVal = false;
    double numVal = 0.0;
    std::string strVal;
    std::vector<JsonValue> arrVal;
    std::map<std::string, JsonValue> objVal;

    JsonValue() = default;
    explicit JsonValue(bool b) : type(Type::Bool), boolVal(b) {}
    explicit JsonValue(int n) : type(Type::Number), numVal(static_cast<double>(n)) {}
    explicit JsonValue(int64_t n) : type(Type::Number), numVal(static_cast<double>(n)) {}
    explicit JsonValue(double n) : type(Type::Number), numVal(n) {}
    explicit JsonValue(float n) : type(Type::Number), numVal(static_cast<double>(n)) {}
    explicit JsonValue(std::string s) : type(Type::String), strVal(std::move(s)) {}
    explicit JsonValue(const char* s) : type(Type::String), strVal(s ? s : "") {}

    static JsonValue makeArray() {
        JsonValue v;
        v.type = Type::Array;
        return v;
    }

    static JsonValue makeObject() {
        JsonValue v;
        v.type = Type::Object;
        return v;
    }

    bool isNull() const { return type == Type::Null; }
    bool isBool() const { return type == Type::Bool; }
    bool isNumber() const { return type == Type::Number; }
    bool isString() const { return type == Type::String; }
    bool isArray() const { return type == Type::Array; }
    bool isObject() const { return type == Type::Object; }

    bool asBool(bool def = false) const { return isBool() ? boolVal : def; }
    int asInt(int def = 0) const { return isNumber() ? static_cast<int>(numVal) : def; }
    int64_t asInt64(int64_t def = 0) const { return isNumber() ? static_cast<int64_t>(numVal) : def; }
    double asDouble(double def = 0.0) const { return isNumber() ? numVal : def; }
    float asFloat(float def = 0.0f) const { return isNumber() ? static_cast<float>(numVal) : def; }
    std::string asString(const std::string& def = "") const { return isString() ? strVal : def; }

    const JsonValue* get(const std::string& key) const {
        if (!isObject()) return nullptr;
        auto it = objVal.find(key);
        return (it != objVal.end()) ? &it->second : nullptr;
    }

    bool getBool(const std::string& key, bool def = false) const {
        const auto* v = get(key);
        return v ? v->asBool(def) : def;
    }
    int getInt(const std::string& key, int def = 0) const {
        const auto* v = get(key);
        return v ? v->asInt(def) : def;
    }
    int64_t getInt64(const std::string& key, int64_t def = 0) const {
        const auto* v = get(key);
        return v ? v->asInt64(def) : def;
    }
    float getFloat(const std::string& key, float def = 0.0f) const {
        const auto* v = get(key);
        return v ? v->asFloat(def) : def;
    }
    std::string getString(const std::string& key, const std::string& def = "") const {
        const auto* v = get(key);
        return v ? v->asString(def) : def;
    }

    void set(const std::string& key, JsonValue v) {
        if (type != Type::Object) {
            type = Type::Object;
            objVal.clear();
        }
        objVal[key] = std::move(v);
    }

    void push(JsonValue v) {
        if (type != Type::Array) {
            type = Type::Array;
            arrVal.clear();
        }
        arrVal.push_back(std::move(v));
    }

    static void appendEscaped(std::string& out, const std::string& s) {
        out.push_back('"');
        for (unsigned char c : s) {
            switch (c) {
                case '"':  out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\b': out += "\\b"; break;
                case '\f': out += "\\f"; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                default:
                    if (c < 0x20) {
                        char buf[8];
                        std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                        out += buf;
                    } else {
                        out.push_back(static_cast<char>(c));
                    }
                    break;
            }
        }
        out.push_back('"');
    }

    std::string dump(int indent = 2, int depth = 0) const {
        std::string out;
        std::string pad(depth * indent, ' ');
        std::string inner((depth + 1) * indent, ' ');
        switch (type) {
            case Type::Null:   return "null";
            case Type::Bool:   return boolVal ? "true" : "false";
            case Type::Number: {
                char buf[64];
                double iPart = static_cast<double>(static_cast<int64_t>(numVal));
                if (numVal == iPart && numVal >= -9e15 && numVal <= 9e15) {
                    std::snprintf(buf, sizeof(buf), "%lld", static_cast<long long>(static_cast<int64_t>(numVal)));
                } else {
                    std::snprintf(buf, sizeof(buf), "%.4f", numVal);
                }
                return buf;
            }
            case Type::String:
                appendEscaped(out, strVal);
                return out;
            case Type::Array:
                if (arrVal.empty()) return "[]";
                out += "[\n";
                for (size_t i = 0; i < arrVal.size(); ++i) {
                    out += inner;
                    out += arrVal[i].dump(indent, depth + 1);
                    if (i + 1 < arrVal.size()) out.push_back(',');
                    out.push_back('\n');
                }
                out += pad;
                out.push_back(']');
                return out;
            case Type::Object:
                if (objVal.empty()) return "{}";
                out += "{\n";
                size_t i = 0;
                for (const auto& kv : objVal) {
                    out += inner;
                    appendEscaped(out, kv.first);
                    out += ": ";
                    out += kv.second.dump(indent, depth + 1);
                    if (++i < objVal.size()) out.push_back(',');
                    out.push_back('\n');
                }
                out += pad;
                out.push_back('}');
                return out;
        }
        return "null";
    }
};

class JsonParser {
public:
    static bool parse(const std::string& input, JsonValue& out) {
        JsonParser p(input);
        p.skipWs();
        if (!p.parseValue(out)) return false;
        p.skipWs();
        return p.pos_ == p.src_.size();
    }

private:
    const std::string& src_;
    size_t pos_ = 0;

    explicit JsonParser(const std::string& s) : src_(s) {}

    void skipWs() {
        while (pos_ < src_.size() && std::isspace(static_cast<unsigned char>(src_[pos_]))) {
            ++pos_;
        }
    }

    char peek() const { return pos_ < src_.size() ? src_[pos_] : '\0'; }
    char get() { return pos_ < src_.size() ? src_[pos_++] : '\0'; }

    bool parseValue(JsonValue& out) {
        skipWs();
        char c = peek();
        if (c == '{') return parseObject(out);
        if (c == '[') return parseArray(out);
        if (c == '"') return parseString(out);
        if (c == 't') return parseLiteral("true", JsonValue(true), out);
        if (c == 'f') return parseLiteral("false", JsonValue(false), out);
        if (c == 'n') return parseLiteral("null", JsonValue(), out);
        if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) return parseNumber(out);
        return false;
    }

    bool parseLiteral(const char* lit, JsonValue val, JsonValue& out) {
        size_t i = 0;
        while (lit[i] != '\0') {
            if (get() != lit[i]) return false;
            ++i;
        }
        out = std::move(val);
        return true;
    }

    bool parseNumber(JsonValue& out) {
        size_t start = pos_;
        if (peek() == '-') ++pos_;
        if (!std::isdigit(static_cast<unsigned char>(peek()))) return false;
        while (std::isdigit(static_cast<unsigned char>(peek()))) ++pos_;
        if (peek() == '.') {
            ++pos_;
            if (!std::isdigit(static_cast<unsigned char>(peek()))) return false;
            while (std::isdigit(static_cast<unsigned char>(peek()))) ++pos_;
        }
        if (peek() == 'e' || peek() == 'E') {
            ++pos_;
            if (peek() == '+' || peek() == '-') ++pos_;
            if (!std::isdigit(static_cast<unsigned char>(peek()))) return false;
            while (std::isdigit(static_cast<unsigned char>(peek()))) ++pos_;
        }
        std::string sub = src_.substr(start, pos_ - start);
        char* endPtr = nullptr;
        double d = std::strtod(sub.c_str(), &endPtr);
        if (endPtr == sub.c_str()) return false;
        out = JsonValue(d);
        return true;
    }

    static void appendUtf8(std::string& out, uint32_t cp) {
        if (cp <= 0x7F) {
            out.push_back(static_cast<char>(cp));
        } else if (cp <= 0x7FF) {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp <= 0xFFFF) {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }

    bool parseHex4(uint32_t& out) {
        out = 0;
        for (int i = 0; i < 4; ++i) {
            char c = get();
            out <<= 4;
            if (c >= '0' && c <= '9') out |= static_cast<uint32_t>(c - '0');
            else if (c >= 'a' && c <= 'f') out |= static_cast<uint32_t>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') out |= static_cast<uint32_t>(c - 'A' + 10);
            else return false;
        }
        return true;
    }

    bool parseRawString(std::string& out) {
        if (get() != '"') return false;
        out.clear();
        while (pos_ < src_.size()) {
            char c = get();
            if (c == '"') return true;
            if (c == '\\') {
                char e = get();
                switch (e) {
                    case '"':  out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/':  out.push_back('/'); break;
                    case 'b':  out.push_back('\b'); break;
                    case 'f':  out.push_back('\f'); break;
                    case 'n':  out.push_back('\n'); break;
                    case 'r':  out.push_back('\r'); break;
                    case 't':  out.push_back('\t'); break;
                    case 'u': {
                        uint32_t cp = 0;
                        if (!parseHex4(cp)) return false;
                        if (cp >= 0xD800 && cp <= 0xDBFF && pos_ + 1 < src_.size() &&
                            src_[pos_] == '\\' && src_[pos_ + 1] == 'u') {
                            pos_ += 2;
                            uint32_t low = 0;
                            if (!parseHex4(low)) return false;
                            cp = 0x10000 + (((cp - 0xD800) << 10) | (low - 0xDC00));
                        }
                        appendUtf8(out, cp);
                        break;
                    }
                    default: return false;
                }
            } else {
                out.push_back(c);
            }
        }
        return false;
    }

    bool parseString(JsonValue& out) {
        std::string s;
        if (!parseRawString(s)) return false;
        out = JsonValue(std::move(s));
        return true;
    }

    bool parseArray(JsonValue& out) {
        if (get() != '[') return false;
        out = JsonValue::makeArray();
        skipWs();
        if (peek() == ']') { ++pos_; return true; }
        while (true) {
            JsonValue elem;
            if (!parseValue(elem)) return false;
            out.push(std::move(elem));
            skipWs();
            char c = get();
            if (c == ']') return true;
            if (c != ',') return false;
        }
    }

    bool parseObject(JsonValue& out) {
        if (get() != '{') return false;
        out = JsonValue::makeObject();
        skipWs();
        if (peek() == '}') { ++pos_; return true; }
        while (true) {
            skipWs();
            std::string key;
            if (!parseRawString(key)) return false;
            skipWs();
            if (get() != ':') return false;
            JsonValue val;
            if (!parseValue(val)) return false;
            out.set(key, std::move(val));
            skipWs();
            char c = get();
            if (c == '}') return true;
            if (c != ',') return false;
        }
    }
};

} // namespace vimo
