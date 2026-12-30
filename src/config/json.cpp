#include "config/json.hpp"

#include <charconv>

namespace etu {

namespace {

constexpr int kMaxDepth = 64;

void AppendUtf8(std::string& out, unsigned int code) {
    if (code < 0x80) {
        out += static_cast<char>(code);
    } else if (code < 0x800) {
        out += static_cast<char>(0xC0 | (code >> 6));
        out += static_cast<char>(0x80 | (code & 0x3F));
    } else if (code < 0x10000) {
        out += static_cast<char>(0xE0 | (code >> 12));
        out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (code & 0x3F));
    } else {
        out += static_cast<char>(0xF0 | (code >> 18));
        out += static_cast<char>(0x80 | ((code >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (code & 0x3F));
    }
}

class Parser {
public:
    explicit Parser(std::string_view text) : text_(text) {}

    std::optional<Json> Run() {
        Json value;
        if (!Value(value, 0)) {
            return std::nullopt;
        }
        SkipBlanks();
        if (position_ != text_.size()) {
            return std::nullopt;
        }
        return value;
    }

private:
    void SkipBlanks() {
        while (position_ < text_.size()) {
            const char character = text_[position_];
            if (character != ' ' && character != '\t' && character != '\r' && character != '\n') {
                return;
            }
            ++position_;
        }
    }

    bool Take(char expected) {
        SkipBlanks();
        if (position_ < text_.size() && text_[position_] == expected) {
            ++position_;
            return true;
        }
        return false;
    }

    bool Word(std::string_view word) {
        if (text_.substr(position_, word.size()) != word) {
            return false;
        }
        position_ += word.size();
        return true;
    }

    bool Value(Json& out, int depth) {
        SkipBlanks();
        if (depth > kMaxDepth || position_ >= text_.size()) {
            return false;
        }
        switch (text_[position_]) {
        case '{': return ObjectValue(out, depth);
        case '[': return ArrayValue(out, depth);
        case '"': return StringValue(out);
        case 't': out = Json(true); return Word("true");
        case 'f': out = Json(false); return Word("false");
        case 'n': out = Json(); return Word("null");
        default: return NumberValue(out);
        }
    }

    bool ObjectValue(Json& out, int depth) {
        ++position_;
        Json::Object members;
        if (!Take('}')) {
            do {
                SkipBlanks();
                std::string key;
                Json value;
                if (!Text(key) || !Take(':') || !Value(value, depth + 1)) {
                    return false;
                }
                members.emplace_back(std::move(key), std::move(value));
            } while (Take(','));
            if (!Take('}')) {
                return false;
            }
        }
        out = Json(std::move(members));
        return true;
    }

    bool ArrayValue(Json& out, int depth) {
        ++position_;
        Json::Array items;
        if (!Take(']')) {
            do {
                Json value;
                if (!Value(value, depth + 1)) {
                    return false;
                }
                items.push_back(std::move(value));
            } while (Take(','));
            if (!Take(']')) {
                return false;
            }
        }
        out = Json(std::move(items));
        return true;
    }

    bool StringValue(Json& out) {
        std::string text;
        if (!Text(text)) {
            return false;
        }
        out = Json(std::move(text));
        return true;
    }

    bool NumberValue(Json& out) {
        double number = 0.0;
        const char* begin = text_.data() + position_;
        const char* end = text_.data() + text_.size();
        const auto [next, error] = std::from_chars(begin, end, number);
        if (error != std::errc{} || !std::isfinite(number)) {
            return false;
        }
        position_ += static_cast<std::size_t>(next - begin);
        out = Json(number);
        return true;
    }

    bool HexUnit(unsigned int& unit) {
        if (position_ + 4 > text_.size()) {
            return false;
        }
        const char* begin = text_.data() + position_;
        const auto [next, error] = std::from_chars(begin, begin + 4, unit, 16);
        if (error != std::errc{} || next != begin + 4) {
            return false;
        }
        position_ += 4;
        return true;
    }

    bool UnicodeEscape(std::string& out) {
        unsigned int unit = 0;
        if (!HexUnit(unit)) {
            return false;
        }
        if (unit >= 0xD800 && unit <= 0xDBFF) {
            unsigned int low = 0;
            if (!Word("\\u") || !HexUnit(low) || low < 0xDC00 || low > 0xDFFF) {
                return false;
            }
            unit = 0x10000 + ((unit - 0xD800) << 10) + (low - 0xDC00);
        } else if (unit >= 0xDC00 && unit <= 0xDFFF) {
            return false;
        }
        AppendUtf8(out, unit);
        return true;
    }

    bool Text(std::string& out) {
        if (position_ >= text_.size() || text_[position_] != '"') {
            return false;
        }
        ++position_;
        while (position_ < text_.size()) {
            const char character = text_[position_++];
            if (character == '"') {
                return true;
            }
            if (character != '\\') {
                out += character;
                continue;
            }
            if (position_ >= text_.size()) {
                return false;
            }
            switch (text_[position_++]) {
            case '"': out += '"'; break;
            case '\\': out += '\\'; break;
            case '/': out += '/'; break;
            case 'b': out += '\b'; break;
            case 'f': out += '\f'; break;
            case 'n': out += '\n'; break;
            case 'r': out += '\r'; break;
            case 't': out += '\t'; break;
            case 'u':
                if (!UnicodeEscape(out)) {
                    return false;
                }
                break;
            default: return false;
            }
        }
        return false;
    }

    std::string_view text_;
    std::size_t position_ = 0;
};

void WriteText(std::string& out, std::string_view text) {
    out += '"';
    for (const char character : text) {
        switch (character) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (static_cast<unsigned char>(character) < 0x20) {
                char buffer[8]{};
                std::snprintf(buffer, sizeof(buffer), "\\u%04x", static_cast<unsigned int>(character));
                out += buffer;
            } else {
                out += character;
            }
        }
    }
    out += '"';
}

void WriteNumber(std::string& out, double number) {
    char buffer[64]{};
    const auto [end, error] = std::to_chars(buffer, buffer + sizeof(buffer), number);
    out += error == std::errc{} ? std::string_view(buffer, static_cast<std::size_t>(end - buffer)) : std::string_view("0");
}

void WriteIndent(std::string& out, int depth) {
    out += '\n';
    out.append(static_cast<std::size_t>(depth) * 4, ' ');
}

}

std::optional<Json> Json::Parse(std::string_view text) {
    if (text.starts_with("\xEF\xBB\xBF")) {
        text.remove_prefix(3);
    }
    return Parser(text).Run();
}

std::string Json::Dump() const {
    std::string out;
    Write(out, 0);
    return out;
}

const Json* Json::Find(std::string_view key) const {
    if (const Object* object = AsObject()) {
        for (const auto& [name, value] : *object) {
            if (name == key) {
                return &value;
            }
        }
    }
    return nullptr;
}

void Json::Set(std::string_view key, Json value) {
    if (!AsObject()) {
        value_ = Object{};
    }
    for (auto& [name, current] : *AsObject()) {
        if (name == key) {
            current = std::move(value);
            return;
        }
    }
    AsObject()->emplace_back(std::string(key), std::move(value));
}

void Json::Erase(std::string_view key) {
    if (Object* object = AsObject()) {
        std::erase_if(*object, [key](const Member& member) { return member.first == key; });
    }
}

void Json::Write(std::string& out, int depth) const {
    if (const bool* boolean = AsBool()) {
        out += *boolean ? "true" : "false";
    } else if (const double* number = AsNumber()) {
        WriteNumber(out, *number);
    } else if (const std::string* text = AsString()) {
        WriteText(out, *text);
    } else if (const Array* array = AsArray()) {
        out += '[';
        for (std::size_t index = 0; index < array->size(); ++index) {
            if (index > 0) {
                out += ',';
            }
            WriteIndent(out, depth + 1);
            (*array)[index].Write(out, depth + 1);
        }
        if (!array->empty()) {
            WriteIndent(out, depth);
        }
        out += ']';
    } else if (const Object* object = AsObject()) {
        out += '{';
        for (std::size_t index = 0; index < object->size(); ++index) {
            if (index > 0) {
                out += ',';
            }
            WriteIndent(out, depth + 1);
            WriteText(out, (*object)[index].first);
            out += ": ";
            (*object)[index].second.Write(out, depth + 1);
        }
        if (!object->empty()) {
            WriteIndent(out, depth);
        }
        out += '}';
    } else {
        out += "null";
    }
}

}