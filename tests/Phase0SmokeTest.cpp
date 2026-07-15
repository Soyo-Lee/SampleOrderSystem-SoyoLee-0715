// docs/PLAN.md Phase 0 완료 기준 스모크 테스트:
//  1) gtest 빌드 확인 (항상 성공하는 자명한 테스트)
//  2) 반입한 JSON 라이브러리로 data/samples.json 예시 파일 파싱 1건
//  3) 한글 시료명/고객명을 포함한 예시 데이터 저장 -> 재실행(재로딩) -> 조회 왕복
//  4) 콘솔 입출력 추상화 경유 한글 문자열 왕복(코드페이지 설정 자체는 실제 콘솔에서
//     `verify`로 육안 확인하고, 여기서는 인코딩 경로가 문자열을 훼손하지 않는지 확인)
#include <cstdio>
#include <string>

#include <gtest/gtest.h>

#include "Repository/Json/JsonParser.h"
#include "Repository/Json/JsonWriter.h"
#include "Repository/JsonFileRepository.h"
#include "TestSupport/FakeConsoleIO.h"
#include "View/ConsoleEncoding.h"

using std::remove;
using std::string;
using TestSupport::FakeConsoleIO;

// 1) gtest 빌드/실행 자체가 되는지 확인하는 자명한 테스트.
TEST(Phase0SmokeTest, GoogleTestBuildAndRunWorks) {
    EXPECT_EQ(1 + 1, 2);
}

// 2) data/samples.json 예시 파일(한글 시료명 포함)을 실제로 파싱한다.
// CopyDataFiles/CopyTestDataFiles 빌드 타겟이 실행 파일 옆에 data/를 복사해 두므로
// 상대 경로 "data/samples.json"으로 접근할 수 있다.
TEST(Phase0SmokeTest, ParsesExampleSamplesJsonFile) {
    JsonValue samples = JsonParser::ParseFile("data/samples.json");

    ASSERT_TRUE(samples.IsArray());
    ASSERT_GE(samples.AsArray().size(), 1u);
    EXPECT_EQ(samples[0]["id"].AsString(), "SMP-001");
    EXPECT_EQ(samples[0]["name"].AsString(), "실리콘 웨이퍼 200mm");
}

TEST(Phase0SmokeTest, ParsesExampleOrdersJsonFileWithMultipleStatuses) {
    JsonValue orders = JsonParser::ParseFile("data/orders.json");

    ASSERT_TRUE(orders.IsArray());
    ASSERT_GE(orders.AsArray().size(), 4u);
    EXPECT_EQ(orders[0]["customerName"].AsString(), "삼성전자");
}

namespace {
class KoreanRoundTripSmokeTest : public ::testing::Test {
protected:
    void TearDown() override {
        remove(path_.c_str());
    }

    string path_ = "phase0_korean_round_trip_smoke_test.json";
};
}  // namespace

// 3) JsonWriter -> 파일 저장 -> JsonParser로 재로딩까지 거쳐도 한글 바이트가 그대로
// 보존되는지 확인한다.
TEST_F(KoreanRoundTripSmokeTest, JsonWriterAndParserPreserveKoreanText) {
    const string sampleName = "질화갈륨 에피웨이퍼";
    const string customerName = "한양대학교 반도체연구소";

    JsonValue order = JsonValue::MakeObject();
    order["sampleName"] = JsonValue(sampleName);
    order["customerName"] = JsonValue(customerName);

    JsonWriter::SaveToFile(order, path_, /*pretty=*/true);

    JsonValue reloaded = JsonParser::ParseFile(path_);
    EXPECT_EQ(reloaded["sampleName"].AsString(), sampleName);
    EXPECT_EQ(reloaded["customerName"].AsString(), customerName);
    EXPECT_EQ(reloaded["sampleName"].AsString().size(), sampleName.size());
}

// "등록 -> 종료 -> 재실행 -> 조회" 시나리오를 JsonFileRepository 인스턴스를 새로
// 만들어 재현한다(프로세스 재시작 대신 저장소 객체의 scope를 끊어 재로딩을 강제).
TEST_F(KoreanRoundTripSmokeTest, JsonFileRepositoryPreservesKoreanTextAcrossRestarts) {
    const string sampleName = "질화갈륨 에피웨이퍼";
    string sampleId;

    {
        JsonFileRepository repo(path_);
        JsonValue record = JsonValue::MakeObject();
        record["name"] = JsonValue(sampleName);
        JsonValue created = repo.Create(record);
        sampleId = created["id"].AsString();
    }

    JsonFileRepository reopened(path_);
    const JsonValue* found = reopened.ReadById(sampleId);

    ASSERT_NE(found, nullptr);
    EXPECT_EQ((*found)["name"].AsString(), sampleName);

    // 육안 확인용 (자동 검증은 위 EXPECT로 수행). Windows Terminal + CP_UTF8에서
    // 실행하면 콘솔에 한글이 깨지지 않고 출력된다.
    std::printf("[Phase0SmokeTest] reloaded name: %s\n", (*found)["name"].AsString().c_str());
}

// 4) 콘솔 입출력 추상화(IConsoleIO)를 경유해도 한글 문자열이 훼손되지 않는지
// 확인한다. 실제 콘솔 코드페이지(CP_UTF8) 자체는 자동 테스트로 검증할 수 없으므로
// (콘솔이 없는 CI/파이프 환경도 있음), `View::configureConsoleForUtf8()`가
// 예외 없이 호출되는지와 IConsoleIO 경유 문자열 보존을 함께 확인한다.
TEST(Phase0SmokeTest, ConfigureConsoleForUtf8DoesNotThrow) {
    EXPECT_NO_THROW(View::configureConsoleForUtf8());
}

TEST(Phase0SmokeTest, FakeConsoleIoRoundTripsKoreanTextUnchanged) {
    FakeConsoleIO io;
    const string message = "시료명: 실리콘 웨이퍼-8인치, 고객명: SK하이닉스\n";

    io.write(message);

    EXPECT_EQ(io.allOutput(), message);
}
