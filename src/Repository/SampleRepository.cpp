// 1. 대응 헤더
#include "SampleRepository.h"

// 2. 표준 라이브러리
#include <utility>

// 3. 프로젝트 헤더
#include "SampleJson.h"

namespace Repository {

SampleRepository::SampleRepository(std::string filePath)
    : repository_(std::make_unique<JsonFileRepository>(std::move(filePath), "id")) {
}

std::vector<Model::Sample> SampleRepository::findAll() const {
    std::vector<Model::Sample> result;
    const auto& records = repository_->ReadAll();
    result.reserve(records.size());
    for (const auto& record : records) {
        result.push_back(sampleFromJson(record));
    }
    return result;
}

std::optional<Model::Sample> SampleRepository::findById(const std::string& id) const {
    const JsonValue* record = repository_->ReadById(id);
    if (record == nullptr) {
        return std::nullopt;
    }
    return sampleFromJson(*record);
}

Model::Sample SampleRepository::create(Model::Sample sample) {
    const JsonValue created = repository_->Create(toJson(sample));
    return sampleFromJson(created);
}

bool SampleRepository::update(const Model::Sample& sample) {
    return repository_->Update(sample.id, toJson(sample).AsObject());
}

bool SampleRepository::remove(const std::string& id) {
    return repository_->Delete(id);
}

}  // namespace Repository
