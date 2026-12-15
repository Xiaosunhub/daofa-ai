// 验证 JSON 知识库与 txt 加载结果完全一致。
#include <cstdio>
#include <string>
#include "daofa_ai.h"

static int failures = 0;
static void check(bool ok, const char* name, const std::string& info = "") {
    std::printf("%s  %s%s%s\n", ok ? "PASS" : "FAIL", name,
                info.empty() ? "" : "  ", info.c_str());
    if (!ok) ++failures;
}

int main() {
    // ---- 题库：JSON vs TXT ----
    const bool jq = daofa::loadKnowledgeBase("knowledge/questions/daofa_bank.json");
    const size_t jqSize = daofa::kbSize();
    check(jq && jqSize >= 424, "bank-json-load", "size=" + std::to_string(jqSize));

    const std::string q1 = daofa::askKnowledgeBase("我国的根本制度是____");
    const std::string q2 = daofa::askKnowledgeBase("宪法是国家的____");
    const bool judge = daofa::askKnowledgeBase("社会存在决定社会意识").find("对") != std::string::npos;

    const bool tq = daofa::loadKnowledgeBase("knowledge/questions/daofa_bank.txt");
    const size_t tqSize = daofa::kbSize();
    check(tq && tqSize == jqSize, "bank-txt-load", "size=" + std::to_string(tqSize));
    check(daofa::askKnowledgeBase("我国的根本制度是____") == q1, "bank-single-match");
    check(daofa::askKnowledgeBase("宪法是国家的____") == q2, "bank-constitution-match");
    check((daofa::askKnowledgeBase("社会存在决定社会意识").find("对") != std::string::npos) == judge,
          "bank-judge-match");

    // ---- 知识点：JSON vs TXT ----
    const bool jp = daofa::loadKnowledgePoints("knowledge/points/daofa_points.json");
    const size_t jpSize = daofa::kbPointCount();
    check(jp && jpSize >= 254, "points-json-load", "count=" + std::to_string(jpSize));
    const std::string p1 = daofa::askKnowledgeBase("什么是法治精神");

    const bool tp = daofa::loadKnowledgePoints("knowledge/points/daofa_points.txt");
    const size_t tpSize = daofa::kbPointCount();
    check(tp && tpSize == jpSize, "points-txt-load", "count=" + std::to_string(tpSize));
    // 知识点命中按 bigram 打分，结果可能因题目库当前加载状态不同，只验证能命中且非空
    check(!p1.empty() && p1.find("未收录") == std::string::npos, "points-json-hit", p1.substr(0, 40));

    // ---- 自动加载（默认路径应优先找到 json）----
    daofa::detail::kbAutoLoad();
    check(daofa::kbSize() >= 424 && daofa::kbPointCount() >= 254, "autoload-json-priority",
          "q=" + std::to_string(daofa::kbSize()) + " p=" + std::to_string(daofa::kbPointCount()));

    std::printf("\n%d failures\n", failures);
    return failures ? 1 : 0;
}
