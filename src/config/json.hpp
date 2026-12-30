#pragma once

namespace etu {

class Json {
public:
    using Array = std::vector<Json>;
    using Member = std::pair<std::string, Json>;
    using Object = std::vector<Member>;

    Json() = default;
    Json(bool value) : value_(value) {}
    Json(double value) : value_(value) {}
    Json(int value) : value_(static_cast<double>(value)) {}
    Json(unsigned int value) : value_(static_cast<double>(value)) {}
    Json(const char* value) : value_(std::string(value)) {}
    Json(std::string value) : value_(std::move(value)) {}
    Json(Array value) : value_(std::move(value)) {}
    Json(Object value) : value_(std::move(value)) {}

    static std::optional<Json> Parse(std::string_view text);
    std::string Dump() const;

    const bool* AsBool() const { return std::get_if<bool>(&value_); }
    const double* AsNumber() const { return std::get_if<double>(&value_); }
    const std::string* AsString() const { return std::get_if<std::string>(&value_); }
    const Array* AsArray() const { return std::get_if<Array>(&value_); }
    const Object* AsObject() const { return std::get_if<Object>(&value_); }
    Object* AsObject() { return std::get_if<Object>(&value_); }

    const Json* Find(std::string_view key) const;
    void Set(std::string_view key, Json value);
    void Erase(std::string_view key);

private:
    void Write(std::string& out, int depth) const;

    std::variant<std::nullptr_t, bool, double, std::string, Array, Object> value_{nullptr};
};

}