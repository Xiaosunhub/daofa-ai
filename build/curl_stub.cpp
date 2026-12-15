// 仅用于离线验证知识库逻辑：提供 libcurl 的桩实现，避免链接真实 libcurl。
// 知识库路径完全不调用这些函数，它们只是为了让链接器满意。
// 类型与 extern "C" 声明由 daofa_ai.h（DAOFAI_USE_CURL_HEADERS=0 分支）提供。
#include "daofa_ai.h"

extern "C" {

CURLcode curl_global_init(long) { return 0; }
CURL* curl_easy_init() { return nullptr; }
CURLcode curl_easy_setopt(CURL*, int, ...) { return 0; }
CURLcode curl_easy_perform(CURL*) { return 0; }
CURLcode curl_easy_getinfo(CURL*, int, ...) { return 0; }
void curl_easy_cleanup(CURL*) {}
const char* curl_easy_strerror(CURLcode) { return ""; }
curl_slist* curl_slist_append(curl_slist* list, const char*) { return list; }
void curl_slist_free_all(curl_slist*) {}

}
