#pragma once

// 1. 표준 라이브러리
#include <memory>
#include <optional>
#include <string>
#include <vector>

// 2. 프로젝트 헤더
#include "JsonFileRepository.h"
#include "Model/Order.h"

namespace Repository {

// data/orders.json(orderId 필드 기준) 타입 있는 CRUD 저장소.
class OrderRepository {
public:
    explicit OrderRepository(std::string filePath);

    std::vector<Model::Order> findAll() const;
    std::optional<Model::Order> findById(const std::string& orderId) const;
    Model::Order create(Model::Order order);
    bool update(const Model::Order& order);
    bool remove(const std::string& orderId);

private:
    std::unique_ptr<JsonFileRepository> repository_;
};

}  // namespace Repository
