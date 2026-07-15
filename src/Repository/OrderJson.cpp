// 1. 대응 헤더
#include "OrderJson.h"

// 2. 표준 라이브러리
#include <optional>
#include <string>

namespace Repository {

namespace {

std::string readString(const JsonValue& json, const std::string& key, const std::string& fallback) {
    if (!json.IsObject() || !json.HasKey(key) || !json[key].IsString()) {
        return fallback;
    }
    return json[key].AsString();
}

double readNumber(const JsonValue& json, const std::string& key, double fallback) {
    if (!json.IsObject() || !json.HasKey(key) || !json[key].IsNumber()) {
        return fallback;
    }
    return json[key].AsNumber();
}

// optional<int> 필드: 키가 없거나 null이거나 숫자가 아니면 nullopt.
std::optional<int> readOptionalInt(const JsonValue& json, const std::string& key) {
    if (!json.IsObject() || !json.HasKey(key) || !json[key].IsNumber()) {
        return std::nullopt;
    }
    return static_cast<int>(json[key].AsNumber());
}

// optional<string> 필드: 키가 없거나 null이거나 문자열이 아니면 nullopt.
std::optional<std::string> readOptionalString(const JsonValue& json, const std::string& key) {
    if (!json.IsObject() || !json.HasKey(key) || !json[key].IsString()) {
        return std::nullopt;
    }
    return json[key].AsString();
}

}  // namespace

JsonValue toJson(const Model::Order& order) {
    JsonValue json = JsonValue::MakeObject();
    json["orderId"] = JsonValue(order.orderId);
    json["sampleId"] = JsonValue(order.sampleId);
    json["customerName"] = JsonValue(order.customerName);
    json["quantity"] = JsonValue(order.quantity);
    json["status"] = JsonValue(order.status);
    json["createdAt"] = JsonValue(order.createdAt);
    json["actualProductionQty"] =
        order.actualProductionQty.has_value() ? JsonValue(order.actualProductionQty.value()) : JsonValue(nullptr);
    json["productionQueuedAt"] =
        order.productionQueuedAt.has_value() ? JsonValue(order.productionQueuedAt.value()) : JsonValue(nullptr);
    json["releasedAt"] = order.releasedAt.has_value() ? JsonValue(order.releasedAt.value()) : JsonValue(nullptr);
    return json;
}

Model::Order orderFromJson(const JsonValue& json) {
    Model::Order order;
    order.orderId = readString(json, "orderId", "");
    order.sampleId = readString(json, "sampleId", "");
    order.customerName = readString(json, "customerName", "");
    order.quantity = static_cast<int>(readNumber(json, "quantity", 0.0));
    order.status = readString(json, "status", "");
    order.createdAt = readString(json, "createdAt", "");
    order.actualProductionQty = readOptionalInt(json, "actualProductionQty");
    order.productionQueuedAt = readOptionalString(json, "productionQueuedAt");
    order.releasedAt = readOptionalString(json, "releasedAt");
    return order;
}

}  // namespace Repository
