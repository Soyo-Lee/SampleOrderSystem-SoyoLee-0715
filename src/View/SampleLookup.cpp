// 1. 대응 헤더
#include "SampleLookup.h"

namespace View {

std::string findSampleName(const std::vector<Model::Sample>& samples, const std::string& sampleId) {
    for (const auto& sample : samples) {
        if (sample.id == sampleId) {
            return sample.name;
        }
    }
    return "(알 수 없는 시료)";
}

}  // namespace View
