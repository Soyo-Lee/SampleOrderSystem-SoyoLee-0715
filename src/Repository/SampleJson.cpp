// 1. 대응 헤더
#include "SampleJson.h"

// 2. 표준 라이브러리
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

}  // namespace

JsonValue toJson(const Model::Sample& sample) {
    JsonValue json = JsonValue::MakeObject();
    json["id"] = JsonValue(sample.id);
    json["name"] = JsonValue(sample.name);
    json["avgProductionTimeMin"] = JsonValue(sample.avgProductionTimeMin);
    json["yield"] = JsonValue(sample.yield);
    json["stockQty"] = JsonValue(sample.stockQty);
    return json;
}

Model::Sample sampleFromJson(const JsonValue& json) {
    Model::Sample sample;
    sample.id = readString(json, "id", "");
    sample.name = readString(json, "name", "");
    sample.avgProductionTimeMin = readNumber(json, "avgProductionTimeMin", 0.0);
    sample.yield = readNumber(json, "yield", 0.0);
    sample.stockQty = static_cast<int>(readNumber(json, "stockQty", 0.0));
    return sample;
}

}  // namespace Repository
