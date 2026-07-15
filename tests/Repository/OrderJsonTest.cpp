// Phase 1: Model::Order <-> JsonValue 직렬화/역직렬화 검증(productionQueuedAt 포함).
#include <gtest/gtest.h>

#include "Model/Order.h"
#include "Repository/OrderJson.h"

namespace {

Model::Order makeFullOrder() {
    Model::Order order;
    order.orderId = "ORD-20260710-0001";
    order.sampleId = "SMP-001";
    order.customerName = "삼성전자";
    order.quantity = 5;
    order.status = "PRODUCING";
    order.createdAt = "2026-07-10T09:00:00";
    order.actualProductionQty = 20;
    order.productionQueuedAt = "2026-07-10T09:05:00";
    order.releasedAt = "2026-07-15T09:34:02";
    return order;
}

}  // namespace

TEST(OrderJsonTest, ToJsonWritesAllPresentFields) {
    JsonValue json = Repository::toJson(makeFullOrder());

    EXPECT_EQ(json["orderId"].AsString(), "ORD-20260710-0001");
    EXPECT_EQ(json["sampleId"].AsString(), "SMP-001");
    EXPECT_EQ(json["customerName"].AsString(), "삼성전자");
    EXPECT_EQ(static_cast<int>(json["quantity"].AsNumber()), 5);
    EXPECT_EQ(json["status"].AsString(), "PRODUCING");
    EXPECT_EQ(json["createdAt"].AsString(), "2026-07-10T09:00:00");
    EXPECT_EQ(static_cast<int>(json["actualProductionQty"].AsNumber()), 20);
    EXPECT_EQ(json["productionQueuedAt"].AsString(), "2026-07-10T09:05:00");
    EXPECT_EQ(json["releasedAt"].AsString(), "2026-07-15T09:34:02");
}

TEST(OrderJsonTest, ToJsonWritesNullForAbsentOptionalFields) {
    Model::Order order;
    order.orderId = "ORD-20260713-0003";
    order.sampleId = "SMP-003";
    order.customerName = "한양대학교 반도체연구소";
    order.quantity = 3;
    order.status = "RESERVED";
    order.createdAt = "2026-07-13T10:15:00";
    // actualProductionQty/productionQueuedAt: nullopt (기본값)

    JsonValue json = Repository::toJson(order);

    EXPECT_TRUE(json["actualProductionQty"].IsNull());
    EXPECT_TRUE(json["productionQueuedAt"].IsNull());
    EXPECT_TRUE(json["releasedAt"].IsNull());
}

TEST(OrderJsonTest, FromJsonRoundTripsPresentOptionalFields) {
    Model::Order original = makeFullOrder();

    Model::Order restored = Repository::orderFromJson(Repository::toJson(original));

    EXPECT_EQ(restored.orderId, original.orderId);
    EXPECT_EQ(restored.sampleId, original.sampleId);
    EXPECT_EQ(restored.customerName, original.customerName);
    EXPECT_EQ(restored.quantity, original.quantity);
    EXPECT_EQ(restored.status, original.status);
    EXPECT_EQ(restored.createdAt, original.createdAt);
    ASSERT_TRUE(restored.actualProductionQty.has_value());
    EXPECT_EQ(restored.actualProductionQty.value(), 20);
    ASSERT_TRUE(restored.productionQueuedAt.has_value());
    EXPECT_EQ(restored.productionQueuedAt.value(), "2026-07-10T09:05:00");
    ASSERT_TRUE(restored.releasedAt.has_value());
    EXPECT_EQ(restored.releasedAt.value(), "2026-07-15T09:34:02");
}

TEST(OrderJsonTest, FromJsonTreatsNullAsAbsentOptionalFields) {
    JsonValue json = JsonValue::MakeObject();
    json["orderId"] = JsonValue("ORD-20260713-0003");
    json["sampleId"] = JsonValue("SMP-003");
    json["customerName"] = JsonValue("한양대학교 반도체연구소");
    json["quantity"] = JsonValue(3);
    json["status"] = JsonValue("RESERVED");
    json["createdAt"] = JsonValue("2026-07-13T10:15:00");
    json["actualProductionQty"] = JsonValue(nullptr);
    json["productionQueuedAt"] = JsonValue(nullptr);
    json["releasedAt"] = JsonValue(nullptr);

    Model::Order restored = Repository::orderFromJson(json);

    EXPECT_FALSE(restored.actualProductionQty.has_value());
    EXPECT_FALSE(restored.productionQueuedAt.has_value());
    EXPECT_FALSE(restored.releasedAt.has_value());
}

TEST(OrderJsonTest, FromJsonUsesDefaultsWhenRequiredFieldsMissing) {
    JsonValue json = JsonValue::MakeObject();
    json["orderId"] = JsonValue("ORD-BROKEN");
    // 나머지 필드 전부 누락(손상된 레코드 가정) - 예외 없이 기본값.

    Model::Order restored;
    EXPECT_NO_THROW(restored = Repository::orderFromJson(json));

    EXPECT_EQ(restored.orderId, "ORD-BROKEN");
    EXPECT_EQ(restored.sampleId, "");
    EXPECT_EQ(restored.quantity, 0);
    EXPECT_FALSE(restored.actualProductionQty.has_value());
    EXPECT_FALSE(restored.productionQueuedAt.has_value());
    EXPECT_FALSE(restored.releasedAt.has_value());
}
