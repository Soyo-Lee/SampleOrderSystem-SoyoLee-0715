// Phase 1: Model::Sample <-> JsonValue 직렬화/역직렬화 검증.
#include <gtest/gtest.h>

#include "Model/Sample.h"
#include "Repository/SampleJson.h"

TEST(SampleJsonTest, ToJsonWritesAllFields) {
    Model::Sample sample;
    sample.id = "SMP-001";
    sample.name = "실리콘 웨이퍼 200mm";
    sample.avgProductionTimeMin = 45.5;
    sample.yield = 0.92;
    sample.stockQty = 12;

    JsonValue json = Repository::toJson(sample);

    EXPECT_EQ(json["id"].AsString(), "SMP-001");
    EXPECT_EQ(json["name"].AsString(), "실리콘 웨이퍼 200mm");
    EXPECT_DOUBLE_EQ(json["avgProductionTimeMin"].AsNumber(), 45.5);
    EXPECT_DOUBLE_EQ(json["yield"].AsNumber(), 0.92);
    EXPECT_EQ(static_cast<int>(json["stockQty"].AsNumber()), 12);
}

TEST(SampleJsonTest, FromJsonRoundTripsAllFields) {
    Model::Sample original;
    original.id = "SMP-002";
    original.name = "갈륨비소 기판";
    original.avgProductionTimeMin = 60.0;
    original.yield = 0.88;
    original.stockQty = 0;

    Model::Sample restored = Repository::sampleFromJson(Repository::toJson(original));

    EXPECT_EQ(restored.id, original.id);
    EXPECT_EQ(restored.name, original.name);
    EXPECT_DOUBLE_EQ(restored.avgProductionTimeMin, original.avgProductionTimeMin);
    EXPECT_DOUBLE_EQ(restored.yield, original.yield);
    EXPECT_EQ(restored.stockQty, original.stockQty);
}

TEST(SampleJsonTest, FromJsonUsesDefaultsWhenFieldsMissing) {
    JsonValue json = JsonValue::MakeObject();
    json["id"] = JsonValue("SMP-003");
    // name/avgProductionTimeMin/yield/stockQty 누락(손상된 레코드 가정) - 예외 없이 기본값.

    Model::Sample restored;
    EXPECT_NO_THROW(restored = Repository::sampleFromJson(json));

    EXPECT_EQ(restored.id, "SMP-003");
    EXPECT_EQ(restored.name, "");
    EXPECT_DOUBLE_EQ(restored.avgProductionTimeMin, 0.0);
    EXPECT_DOUBLE_EQ(restored.yield, 0.0);
    EXPECT_EQ(restored.stockQty, 0);
}
