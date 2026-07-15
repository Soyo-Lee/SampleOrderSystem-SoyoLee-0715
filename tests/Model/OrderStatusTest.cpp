// Phase 1: docs/SPEC.md 2.3절 주문 상태값을 고정(freeze)하는 Model::OrderStatus 검증.
#include <string>

#include <gtest/gtest.h>

#include "Model/OrderStatus.h"

TEST(OrderStatusTest, AllFiveKnownStatusStringsAreValid) {
    EXPECT_TRUE(Model::OrderStatus::isValid(Model::OrderStatus::RESERVED));
    EXPECT_TRUE(Model::OrderStatus::isValid(Model::OrderStatus::REJECTED));
    EXPECT_TRUE(Model::OrderStatus::isValid(Model::OrderStatus::PRODUCING));
    EXPECT_TRUE(Model::OrderStatus::isValid(Model::OrderStatus::CONFIRMED));
    EXPECT_TRUE(Model::OrderStatus::isValid(Model::OrderStatus::RELEASED));
}

TEST(OrderStatusTest, KnownConstantsMatchSpecStrings) {
    EXPECT_EQ(std::string(Model::OrderStatus::RESERVED), "RESERVED");
    EXPECT_EQ(std::string(Model::OrderStatus::REJECTED), "REJECTED");
    EXPECT_EQ(std::string(Model::OrderStatus::PRODUCING), "PRODUCING");
    EXPECT_EQ(std::string(Model::OrderStatus::CONFIRMED), "CONFIRMED");
    EXPECT_EQ(std::string(Model::OrderStatus::RELEASED), "RELEASED");
}

TEST(OrderStatusTest, UnknownOrEmptyStringIsNotValid) {
    EXPECT_FALSE(Model::OrderStatus::isValid("RELEASE"));  // 원본 PDF 오탈자 표기(SPEC 2.3절 참고)
    EXPECT_FALSE(Model::OrderStatus::isValid("UNKNOWN"));
    EXPECT_FALSE(Model::OrderStatus::isValid(""));
}
