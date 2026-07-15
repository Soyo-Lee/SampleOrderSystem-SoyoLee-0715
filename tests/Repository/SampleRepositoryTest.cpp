// Phase 1: data/samples.json CRUD 저장소(SampleRepository). JsonFileRepository +
// Repository::SampleJson을 조합한 타입 있는 CRUD. 파일 없음/빈 배열/손상 케이스에서
// 안전하게 처리한다(CLAUDE.md 6절: 손상 픽스처는 커밋된 고정 파일 사용).
#include <cstdio>
#include <string>

#include <gtest/gtest.h>

#include "Repository/SampleRepository.h"

using std::remove;
using std::string;

namespace {

class SampleRepositoryTest : public ::testing::Test {
protected:
    void TearDown() override {
        remove(path_.c_str());
    }

    string path_ = "sample_repository_test.json";
};

}  // namespace

TEST_F(SampleRepositoryTest, FindAllReturnsEmptyWhenFileDoesNotExist) {
    Repository::SampleRepository repo(path_);
    EXPECT_TRUE(repo.findAll().empty());
}

TEST_F(SampleRepositoryTest, FindAllReturnsEmptyWhenFileContainsEmptyArray) {
    Repository::SampleRepository repo("test_data/empty_array.json");
    EXPECT_TRUE(repo.findAll().empty());
}

TEST_F(SampleRepositoryTest, FindAllReturnsEmptyWhenFileIsCorrupted) {
    Repository::SampleRepository repo("test_data/corrupted_samples.json");
    EXPECT_TRUE(repo.findAll().empty());
}

TEST_F(SampleRepositoryTest, CreateThenFindAllReturnsCreatedSample) {
    Repository::SampleRepository repo(path_);

    Model::Sample sample;
    sample.id = "SMP-100";
    sample.name = "테스트 시료";
    sample.avgProductionTimeMin = 10.0;
    sample.yield = 0.9;
    sample.stockQty = 5;

    repo.create(sample);

    const auto all = repo.findAll();
    ASSERT_EQ(all.size(), 1u);
    EXPECT_EQ(all[0].id, "SMP-100");
    EXPECT_EQ(all[0].name, "테스트 시료");
}

TEST_F(SampleRepositoryTest, FindByIdReturnsMatchingSample) {
    Repository::SampleRepository repo(path_);
    Model::Sample sample;
    sample.id = "SMP-200";
    sample.name = "조회 대상";
    repo.create(sample);

    const auto found = repo.findById("SMP-200");
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->name, "조회 대상");
}

TEST_F(SampleRepositoryTest, FindByIdReturnsNulloptWhenMissing) {
    Repository::SampleRepository repo(path_);
    EXPECT_FALSE(repo.findById("NO-SUCH-ID").has_value());
}

TEST_F(SampleRepositoryTest, UpdateChangesStockQtyAndPersists) {
    Repository::SampleRepository repo(path_);
    Model::Sample sample;
    sample.id = "SMP-300";
    sample.stockQty = 5;
    repo.create(sample);

    sample.stockQty = 20;
    EXPECT_TRUE(repo.update(sample));

    const auto found = repo.findById("SMP-300");
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->stockQty, 20);
}

TEST_F(SampleRepositoryTest, UpdateReturnsFalseWhenIdMissing) {
    Repository::SampleRepository repo(path_);
    Model::Sample sample;
    sample.id = "NO-SUCH-ID";
    EXPECT_FALSE(repo.update(sample));
}

TEST_F(SampleRepositoryTest, CreatePersistsAcrossInstances) {
    {
        Repository::SampleRepository repo(path_);
        Model::Sample sample;
        sample.id = "SMP-400";
        sample.name = "재시작 확인";
        repo.create(sample);
    }

    Repository::SampleRepository reopened(path_);
    const auto found = reopened.findById("SMP-400");
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->name, "재시작 확인");
}
