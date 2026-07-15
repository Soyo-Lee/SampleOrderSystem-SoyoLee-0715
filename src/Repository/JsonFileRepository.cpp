// 반입 출처: Mission1/DataPersistence (원본: https://github.com/Soyo-Lee/Json-Parsing.git,
// JsonParsing/JsonFileRepository.cpp).
#include "JsonFileRepository.h"

#include "Json/JsonParser.h"
#include "Json/JsonWriter.h"

#include <algorithm>
#include <fstream>

using std::exception;
using std::ifstream;
using std::ios;
using std::max;
using std::move;
using std::stoull;
using std::to_string;

JsonFileRepository::JsonFileRepository(string filePath, string idField)
    : filePath_(move(filePath)), idField_(move(idField)), records_(JsonValue::MakeArray())
{
    Load();
}

void JsonFileRepository::Load()
{
    ifstream existing(filePath_, ios::binary);
    if (!existing)
    {
        // 파일 없음: 안전한 기본값(빈 배열)으로 시작한다.
        records_ = JsonValue::MakeArray();
        return;
    }

    try
    {
        records_ = JsonParser::ParseFile(filePath_);
    }
    catch (const exception&)
    {
        // 손상된 JSON(파싱 실패): 예외를 전파하는 대신 빈 배열로 안전하게 시작한다
        // (docs/PLAN.md Phase 1 "파일 없음/빈 배열/손상 케이스에서 안전하게 처리",
        // Mission1 DataPersistence/DataMonitor가 확립한 방어적 패턴).
        records_ = JsonValue::MakeArray();
    }

    if (!records_.IsArray())
    {
        // 최상위가 배열이 아닌 경우(예: 손상되어 단일 Object만 남은 경우)도
        // 안전하게 빈 배열로 취급한다.
        records_ = JsonValue::MakeArray();
    }
}

void JsonFileRepository::Save() const
{
    JsonWriter::SaveToFile(records_, filePath_, /*pretty=*/true);
}

string JsonFileRepository::GenerateNextId() const
{
    unsigned long long maxId = 0;
    for (const JsonValue& entry : records_.AsArray())
    {
        if (entry.IsObject() && entry.HasKey(idField_) && entry[idField_].IsString())
        {
            try
            {
                maxId = max(maxId, stoull(entry[idField_].AsString()));
            }
            catch (const exception&)
            {
                // Non-numeric id (e.g. a caller-supplied id): ignore it for auto-numbering purposes.
            }
        }
    }
    return to_string(maxId + 1);
}

JsonValue JsonFileRepository::Create(JsonValue record)
{
    if (!record.IsObject())
    {
        throw JsonTypeException("JsonFileRepository::Create requires an Object record");
    }

    if (!record.HasKey(idField_))
    {
        record[idField_] = JsonValue(GenerateNextId());
    }

    records_.AsArray().push_back(record);
    Save();
    return record;
}

const JsonValue::ArrayType& JsonFileRepository::ReadAll() const
{
    return records_.AsArray();
}

const JsonValue* JsonFileRepository::ReadById(const string& id) const
{
    for (const JsonValue& entry : records_.AsArray())
    {
        if (entry.IsObject() && entry.HasKey(idField_) && entry[idField_].AsString() == id)
        {
            return &entry;
        }
    }
    return nullptr;
}

bool JsonFileRepository::Update(const string& id, const JsonValue::ObjectType& fields)
{
    for (JsonValue& entry : records_.AsArray())
    {
        if (entry.IsObject() && entry.HasKey(idField_) && entry[idField_].AsString() == id)
        {
            for (const auto& field : fields)
            {
                entry[field.first] = field.second;
            }
            Save();
            return true;
        }
    }
    return false;
}

bool JsonFileRepository::Delete(const string& id)
{
    JsonValue::ArrayType& array = records_.AsArray();
    for (auto it = array.begin(); it != array.end(); ++it)
    {
        if (it->IsObject() && it->HasKey(idField_) && (*it)[idField_].AsString() == id)
        {
            array.erase(it);
            Save();
            return true;
        }
    }
    return false;
}
