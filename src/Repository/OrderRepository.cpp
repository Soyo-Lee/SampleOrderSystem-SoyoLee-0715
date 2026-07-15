// 1. 대응 헤더
#include "OrderRepository.h"

// 2. 표준 라이브러리
#include <utility>

// 3. 프로젝트 헤더
#include "OrderJson.h"

namespace Repository {

OrderRepository::OrderRepository(std::string filePath)
    : repository_(std::make_unique<JsonFileRepository>(std::move(filePath), "orderId")) {
}

std::vector<Model::Order> OrderRepository::findAll() const {
    std::vector<Model::Order> result;
    const auto& records = repository_->ReadAll();
    result.reserve(records.size());
    for (const auto& record : records) {
        result.push_back(orderFromJson(record));
    }
    return result;
}

std::optional<Model::Order> OrderRepository::findById(const std::string& orderId) const {
    const JsonValue* record = repository_->ReadById(orderId);
    if (record == nullptr) {
        return std::nullopt;
    }
    return orderFromJson(*record);
}

Model::Order OrderRepository::create(Model::Order order) {
    const JsonValue created = repository_->Create(toJson(order));
    return orderFromJson(created);
}

bool OrderRepository::update(const Model::Order& order) {
    return repository_->Update(order.orderId, toJson(order).AsObject());
}

bool OrderRepository::remove(const std::string& orderId) {
    return repository_->Delete(orderId);
}

}  // namespace Repository
