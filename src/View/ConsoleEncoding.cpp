// 반입 출처: Mission1/DataMonitor (src/View/ConsoleEncoding.cpp).
#include "ConsoleEncoding.h"

#include <Windows.h>

namespace View {

void configureConsoleForUtf8() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
}

}  // namespace View
