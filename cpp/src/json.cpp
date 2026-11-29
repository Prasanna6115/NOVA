#include "nova/json.hpp"

#include <cctype>
#include <stdexcept>

namespace nova {
namespace {

class Parser {
public:
    explicit Parser(std::string_view text) : text_(text) {}

    JsonObject parse() {
        JsonObject result;
        skip_space();
        expect('{');
        skip_space();
        if (take('}')) {
            finish();
            return result;
        }
        while (true) {
            skip_space();
            const auto key = string();
            skip_space();
            expect(':');
            skip_space();
            const auto value = scalar();
            if (!result.emplace(key, value).second) {
                throw std::runtime_error("duplicate JSON field");
            }
            skip_space();
            if (take('}')) break;
            expect(',');
        }
        finish();
        return result;
    }

private:
    std::string_view text_;
    std::size_t pos_ = 0;

    void skip_space() {
        while (pos_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[pos_]))) ++pos_;
    }
    bool take(char ch) {
        if (pos_ < text_.size() && text_[pos_] == ch) {
            ++pos_;
            return true;
        }
        return false;
    }
    void expect(char ch) {
        if (!take(ch)) throw std::runtime_error("invalid JSON envelope");
    }
    static void append_utf8(std::string& out, unsigned int cp) {
        if (cp <= 0x7f) {
            out.push_back(static_cast<char>(cp));
        } else if (cp <= 0x7ff) {
            out.push_back(static_cast<char>(0xc0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
        } else if (cp <= 0xffff) {
            out.push_back(static_cast<char>(0xe0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3f)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
        } else if (cp <= 0x10ffff) {
            out.push_back(static_cast<char>(0xf0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3f)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3f)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3f)));
        } else {
            throw std::runtime_error("invalid Unicode escape");
        }
    }
    unsigned int hex4() {
        if (pos_ + 4 > text_.size()) throw std::runtime_error("short Unicode escape");
        unsigned int value = 0;
        for (int i = 0; i < 4; ++i) {
            const unsigned char ch = static_cast<unsigned char>(text_[pos_++]);
            value <<= 4;
            if (ch >= '0' && ch <= '9') value |= ch - '0';
            else if (ch >= 'a' && ch <= 'f') value |= ch - 'a' + 10;
            else if (ch >= 'A' && ch <= 'F') value |= ch - 'A' + 10;
            else throw std::runtime_error("invalid Unicode escape");
        }
        return value;
    }
    std::string string() {
        expect('"');
        std::string out;
        while (pos_ < text_.size()) {
            const char ch = text_[pos_++];
            if (ch == '"') return out;
            if (static_cast<unsigned char>(ch) < 0x20) throw std::runtime_error("control character in JSON string");
            if (ch != '\\') {
                out.push_back(ch);
                continue;
            }
            if (pos_ >= text_.size()) throw std::runtime_error("short JSON escape");
            switch (text_[pos_++]) {
                case '"': out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case '/': out.push_back('/'); break;
                case 'b': out.push_back('\b'); break;
                case 'f': out.push_back('\f'); break;
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                case 'u': {
                    unsigned int cp = hex4();
                    if (cp >= 0xd800 && cp <= 0xdbff) {
                        if (pos_ + 2 > text_.size() || text_[pos_] != '\\' || text_[pos_ + 1] != 'u')
                            throw std::runtime_error("missing low surrogate");
                        pos_ += 2;
                        const unsigned int low = hex4();
                        if (low < 0xdc00 || low > 0xdfff) throw std::runtime_error("invalid low surrogate");
                        cp = 0x10000 + ((cp - 0xd800) << 10) + (low - 0xdc00);
                    }
                    append_utf8(out, cp);
                    break;
                }
                default: throw std::runtime_error("invalid JSON escape");
            }
        }
        throw std::runtime_error("unterminated JSON string");
    }
    std::string scalar() {
        if (pos_ < text_.size() && text_[pos_] == '"') return string();
        const auto start = pos_;
        while (pos_ < text_.size() && text_[pos_] != ',' && text_[pos_] != '}' &&
               !std::isspace(static_cast<unsigned char>(text_[pos_]))) {
            if (text_[pos_] == '[' || text_[pos_] == '{') throw std::runtime_error("nested JSON values are not supported");
            ++pos_;
        }
        if (start == pos_) throw std::runtime_error("missing JSON value");
        return std::string(text_.substr(start, pos_ - start));
    }
    void finish() {
        skip_space();
        if (pos_ != text_.size()) throw std::runtime_error("trailing data after JSON object");
    }
};

}  // namespace

JsonObject parse_json_object(std::string_view input) {
    return Parser(input).parse();
}

std::string json_quote(std::string_view input) {
    static const char hex[] = "0123456789abcdef";
    std::string out = "\"";
    for (const unsigned char ch : input) {
        switch (ch) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (ch < 0x20) {
                    out += "\\u00";
                    out.push_back(hex[(ch >> 4) & 0xf]);
                    out.push_back(hex[ch & 0xf]);
                } else {
                    out.push_back(static_cast<char>(ch));
                }
        }
    }
    out.push_back('"');
    return out;
}

}  // namespace nova

