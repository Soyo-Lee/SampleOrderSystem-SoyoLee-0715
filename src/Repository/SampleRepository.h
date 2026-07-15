#pragma once

// 1. 표준 라이브러리
#include <memory>
#include <optional>
#include <string>
#include <vector>

// 2. 프로젝트 헤더
#include "JsonFileRepository.h"
#include "Model/Sample.h"

namespace Repository {

// data/samples.json(id 필드 기준) 타입 있는 CRUD 저장소. JsonFileRepository(범용
// JSON CRUD)와 SampleJson(직렬화)을 조합한다 - 도메인 판정 로직은 없다(계층 책임:
// Repository = 영속화만).
class SampleRepository {
public:
    explicit SampleRepository(std::string filePath);

    std::vector<Model::Sample> findAll() const;
    std::optional<Model::Sample> findById(const std::string& id) const;
    Model::Sample create(Model::Sample sample);
    bool update(const Model::Sample& sample);
    bool remove(const std::string& id);

private:
    std::unique_ptr<JsonFileRepository> repository_;
};

}  // namespace Repository
