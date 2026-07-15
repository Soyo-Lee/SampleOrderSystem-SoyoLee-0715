// Phase 1: data/orders.json CRUD 저장소(OrderRepository). idField="orderId"
// (docs/SPEC.md ADR-004). 파일 없음/빈 배열/손상 케이스에서 안전하게 처리한다.
#include <cstdio>
#include <string>

#include <gtest/gtest.h>

#include "Repository/OrderRepository.h"

using std::remove;
using std::string;

namespace {

class OrderRepositoryTest : public ::testing::Test {
protected:
    void TearDown() override {
        remove(path_.c_str());
    }

    string path_ = "order_repository_test.json";
};

}  // namespace

TEST_F(OrderRepositoryTest, FindAllReturnsEmptyWhenFileDoesNotExist) {
    Repository::OrderRepository repo(path_);
    EXPECT_TRUE(repo.findAll().empty());
}

TEST_F(OrderRepositoryTest, FindAllReturnsEmptyWhenFileIsCorrupted) {
    Repository::OrderRepository repo("test_data/corrupted_orders.json");
    EXPECT_TRUE(repo.findAll().empty());
}

TEST_F(OrderRepositoryTest, CreateThenFindByIdReturnsOrderWithNullOptionalFields) {
    Repository::OrderRepository repo(path_);

    Model::Order order;
    order.orderId = "ORD-100";
    order.sampleId = "SMP-001";
    order.customerName = "테스트 고객";
    order.quantity = 3;
    order.status = "RESERVED";
    order.createdAt = "2026-07-15T09:00:00";

    repo.create(order);

    const auto found = repo.findById("ORD-100");
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->customerName, "테스트 고객");
    EXPECT_FALSE(found->actualProductionQty.has_value());
    EXPECT_FALSE(found->productionQueuedAt.has_value());
}

TEST_F(OrderRepositoryTest, UpdateTransitionsStatusToProducingWithQueuedAt) {
    Repository::OrderRepository repo(path_);
    Model::Order order;
    order.orderId = "ORD-200";
    order.status = "RESERVED";
    repo.create(order);

    order.status = "PRODUCING";
    order.actualProductionQty = 42;
    order.productionQueuedAt = "2026-07-15T10:00:00";
    EXPECT_TRUE(repo.update(order));

    const auto found = repo.findById("ORD-200");
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->status, "PRODUCING");
    ASSERT_TRUE(found->actualProductionQty.has_value());
    EXPECT_EQ(found->actualProductionQty.value(), 42);
    ASSERT_TRUE(found->productionQueuedAt.has_value());
    EXPECT_EQ(found->productionQueuedAt.value(), "2026-07-15T10:00:00");
}

TEST_F(OrderRepositoryTest, UpdateReturnsFalseWhenOrderIdMissing) {
    Repository::OrderRepository repo(path_);
    Model::Order order;
    order.orderId = "NO-SUCH-ORDER";
    EXPECT_FALSE(repo.update(order));
}

TEST_F(OrderRepositoryTest, CreatePersistsAcrossInstances) {
    {
        Repository::OrderRepository repo(path_);
        Model::Order order;
        order.orderId = "ORD-300";
        order.customerName = "재시작 확인";
        repo.create(order);
    }

    Repository::OrderRepository reopened(path_);
    const auto found = reopened.findById("ORD-300");
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->customerName, "재시작 확인");
}
