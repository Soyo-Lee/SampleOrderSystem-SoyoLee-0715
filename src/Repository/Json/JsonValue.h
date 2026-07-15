// 반입 출처: Mission1/DataPersistence (원본: https://github.com/Soyo-Lee/Json-Parsing.git,
// JsonParsing/JsonValue.h). docs/SPEC.md ADR-003 최종 결정 — DataPersistence가 채택한
// 자체 JsonParsing 라이브러리를 이 저장소(미션2)의 JSON 영속화 계층으로 그대로 반입한다.
#pragma once

#include <string>
#include <variant>
#include <vector>
#include <utility>
#include <stdexcept>

using std::monostate;
using std::nullptr_t;
using std::pair;
using std::runtime_error;
using std::string;
using std::variant;
using std::vector;

class JsonValue
{
public:
    // 상수/enum 값은 UPPER_SNAKE 표기 (docs/conventions/coding-convention.md 1.1절)
    enum class Type
    {
        NULL_VALUE,
        BOOLEAN,
        NUMBER,
        STRING,
        ARRAY,
        OBJECT
    };

    using ArrayType = vector<JsonValue>;
    using ObjectType = vector<pair<string, JsonValue>>;

    JsonValue();
    JsonValue(nullptr_t);
    JsonValue(bool value);
    JsonValue(double value);
    JsonValue(int value);
    JsonValue(const char* value);
    JsonValue(string value);
    JsonValue(ArrayType value);
    JsonValue(ObjectType value);

    Type GetType() const { return type_; }

    bool IsNull() const { return type_ == Type::NULL_VALUE; }
    bool IsBoolean() const { return type_ == Type::BOOLEAN; }
    bool IsNumber() const { return type_ == Type::NUMBER; }
    bool IsString() const { return type_ == Type::STRING; }
    bool IsArray() const { return type_ == Type::ARRAY; }
    bool IsObject() const { return type_ == Type::OBJECT; }

    bool AsBoolean() const;
    double AsNumber() const;
    const string& AsString() const;
    const ArrayType& AsArray() const;
    const ObjectType& AsObject() const;
    ArrayType& AsArray();
    ObjectType& AsObject();

    // Array element access (throws if not an array or index out of range).
    JsonValue& operator[](size_t index);
    const JsonValue& operator[](size_t index) const;

    // Object member access. Non-const version inserts a Null entry if the key
    // is missing (matches std::map::operator[] semantics); const version throws.
    JsonValue& operator[](const string& key);
    const JsonValue& operator[](const string& key) const;

    bool HasKey(const string& key) const;

    static JsonValue MakeArray();
    static JsonValue MakeObject();

private:
    Type type_;
    variant<monostate, bool, double, string, ArrayType, ObjectType> value_;
};

class JsonTypeException : public runtime_error
{
public:
    explicit JsonTypeException(const string& message) : runtime_error(message) {}
};
