// 离线验证知识库引擎（不联网、不链接真实 libcurl）。
// 编译：cl /std:c++17 /W4 /EHsc /DDAOFAI_USE_CURL_HEADERS=0 test_kb.cpp curl_stub.cpp
#include "daofa_ai.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

static int g_fail = 0;

static void check(bool ok, const char* name, const std::string& got) {
    if (ok) {
        std::printf("PASS  %s\n", name);
    } else {
        std::printf("FAIL  %s  => [%s]\n", name, got.c_str());
        ++g_fail;
    }
}

static void show(const char* name, const std::string& s) {
    std::printf("  %s:\n%s\n", name, s.c_str());
}

int main() {
    const std::string path = "knowledge/questions/daofa_bank.txt";
    const bool loaded = daofa::loadKnowledgeBase(path);
    std::printf("loaded=%d size=%zu\n", loaded, daofa::kbSize());
    if (!loaded) { std::printf("LOAD FAILED\n"); return 2; }

    // 1) 单选精确命中（题干含 ____，但用户未提供选项）→ 只给解析，不给答案
    {
        const auto r = daofa::kbLookup("我国的根本政治制度是____");
        check(r.found && r.formatted.find("答案：") == std::string::npos &&
              r.formatted.find("解析：") != std::string::npos, "sc-exact", r.formatted);
        show("sc-exact", r.formatted);
    }
    // 2) 单选改写：是什么
    {
        const auto r = daofa::kbLookup("我国的根本政治制度是什么");
        check(r.found, "sc-rephrase", r.formatted);
    }
    // 2b) 别名短问法命中（题干去尾词生成的 aliases）
    {
        const auto r = daofa::kbLookup("我国的根本政治制度");
        check(r.found && r.formatted.find("人民代表大会制度") != std::string::npos, "alias-short", r.formatted);
    }
    {
        const auto r = daofa::kbLookup("公民的人身自由");
        check(r.found, "alias-short-2", r.formatted);
    }
    // 3) 判断题
    {
        const auto r = daofa::kbLookup("宪法具有最高的法律效力，是其他法律的立法基础和立法依据");
        check(r.found && r.formatted.find("对") != std::string::npos, "judge", r.formatted);
    }
    // 4) 未收录
    {
        const auto r = daofa::kbLookup("如何用Python写一个贪吃蛇游戏");
        check(!r.found, "notfound", r.formatted);
    }
    // 5) 选择题选项原序（A=正确答案）
    {
        const std::string q = "我国的根本政治制度是（ ）A.人民代表大会制度 B.社会主义制度 C.基层群众自治制度 D.民族区域自治制度";
        const auto r = daofa::kbLookup(q);
        check(r.found && r.formatted.find("答案：A") != std::string::npos, "remap-same", r.formatted);
    }
    // 6) 选择题选项乱序（正确答案被放在 B）
    {
        const std::string q = "我国的根本政治制度是（ ）A.社会主义制度 B.人民代表大会制度 C.基层群众自治制度 D.民族区域自治制度";
        const auto r = daofa::kbLookup(q);
        check(r.found && r.formatted.find("答案：B") != std::string::npos, "remap-swap", r.formatted);
        show("remap-swap", r.formatted);
    }
    // 7) 多选题：未提供选项 → 只给解析；提供选项 → 给答案字母
    {
        const auto r = daofa::kbLookup("下列属于公民政治权利和自由的有");
        check(r.found && r.formatted.find("答案：") == std::string::npos &&
              r.formatted.find("解析：") != std::string::npos, "multi", r.formatted);
        const auto r2 = daofa::kbLookup("下列属于公民政治权利和自由的有 A.选举权和被选举权 B.言论自由 C.宗教信仰自由 D.受教育权");
        check(r2.found && r2.formatted.find("答案：") != std::string::npos &&
              r2.formatted.find("解析：") != std::string::npos, "multi-opts", r2.formatted);
    }
    // 8) 填空题
    {
        const auto r = daofa::kbLookup("中华人民共和国的一切权力属于____");
        check(r.found && r.formatted.find("人民") != std::string::npos, "fill", r.formatted);
        show("fill", r.formatted);
    }
    // 9) 简答题
    {
        const auto r = daofa::kbLookup("如何做更好的自己");
        check(r.found, "short", r.formatted);
        show("short", r.formatted);
    }
    // 10) 判断题带“对吗”
    {
        const auto r = daofa::kbLookup("宪法规定的是国家生活中某一方面的具体问题，对吗");
        check(r.found && r.formatted.find("错") != std::string::npos, "judge-tail", r.formatted);
    }
    // 11) askKnowledgeBase 未收录返回错误前缀
    {
        const std::string a = daofa::askKnowledgeBase("不存在的题目xyz");
        check(daofa::isError(a), "kb-notfound-err", a);
    }
    // 12) isKnowledgeBaseAnswer
    {
        const auto r = daofa::kbLookup("我国的根本制度是____");
        check(daofa::isKnowledgeBaseAnswer(r.formatted), "isKb", r.formatted);
    }
    // 13) askAI 命中（不联网）返回知识库答案
    {
        const std::string a = daofa::askAI("我国的根本制度是____");
        check(!daofa::isError(a) && daofa::isKnowledgeBaseAnswer(a), "askAI-found", a);
        show("askAI-found", a);
    }
    // 14) 短路：模糊/歧义不会被返回（此处用两条同题干不同答案模拟较难，跳过歧义单测）
    {
        const auto r = daofa::kbLookup("下列属于我国基本政治制度的有 A.民族区域自治制度 B.基层群众自治制度 C.人民代表大会制度 D.多党合作和政治协商制度");
        check(r.found && r.formatted.find("答案：") != std::string::npos, "multi2", r.formatted);
    }
    // 15) 判断题全量往返：题库中每道判断题，引擎作答必须与题库答案一致（保证判断题全对）
    {
        std::ifstream in(path, std::ios::binary);
        std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        int total = 0, bad = 0;
        size_t pos = 0;
        while (pos < content.size()) {
            size_t nl = content.find('\n', pos);
            std::string line = content.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos);
            pos = (nl == std::string::npos) ? content.size() : nl + 1;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty() || line[0] != 'J') continue;
            const size_t p1 = line.find('|'); if (p1 == std::string::npos) continue;
            const size_t p2 = line.find('|', p1 + 1); if (p2 == std::string::npos) continue;
            const size_t p3 = line.find('|', p2 + 1); if (p3 == std::string::npos) continue;
            const size_t p4 = line.find('|', p3 + 1);
            std::string stem = line.substr(p1 + 1, p2 - p1 - 1);
            std::string answer = (p4 == std::string::npos) ? line.substr(p3 + 1) : line.substr(p3 + 1, p4 - p3 - 1);
            const std::string firstStem = stem.substr(0, stem.find(";;"));
            const auto r = daofa::kbLookup(firstStem);
            ++total;
            const bool ok = r.found && r.formatted.find(answer) != std::string::npos;
            if (!ok) { ++bad; std::printf("  J-MISMATCH [%s] expect=%s got=[%s]\n", firstStem.c_str(), answer.c_str(), r.formatted.c_str()); }
        }
        check(bad == 0, "judge-all", "mismatch=" + std::to_string(bad));
        std::printf("  judge-all: %d 道判断题全部往返一致\n", total);
    }

    // 16) 知识点库加载
    {
        const bool ok = daofa::loadKnowledgePoints("knowledge/points/daofa_points.txt");
        check(ok && daofa::kbPointCount() >= 100, "points-load", "count=" + std::to_string(daofa::kbPointCount()));
        std::printf("  points: %zu 条知识点\n", daofa::kbPointCount());
    }
    // 17) 模糊检索：概念问法（题库里没有完整题干）也能命中知识点并返回详细解析
    {
        const auto r = daofa::kbLookup("请你谈谈对法治精神的理解");
        check(r.found && r.isPoint && r.formatted.size() > 80, "point-fuzzy-1", r.formatted);
        show("point-fuzzy-1", r.formatted);
    }
    // 18) 模糊检索：别名命中（改革开放=强国之路）
    {
        const auto r = daofa::kbLookup("为什么说改革开放是强国之路");
        check(r.found && r.isPoint && r.topic.find("改革开放") != std::string::npos, "point-fuzzy-2", r.formatted);
    }
    // 19) 模糊检索：错别字/近似（依法治国 与 法治）
    {
        const auto r = daofa::kbLookup("全面依法治国");
        check(r.found && r.isPoint, "point-fuzzy-3", r.formatted);
    }
    // 20) kbSearch 返回多条候选，按分数降序
    {
        const auto hits = daofa::kbSearch("民族团结", 3);
        bool desc = true;
        for (size_t i = 1; i < hits.size(); ++i) if (hits[i-1].score < hits[i].score) desc = false;
        check(!hits.empty() && desc, "kbSearch", "n=" + std::to_string(hits.size()));
    }
    // 21) 精确题目仍优先于模糊知识点（问具体题目，不能被解析替代）
    {
        const auto r = daofa::kbLookup("我国的根本政治制度是（ ）A.人民代表大会制度 B.社会主义制度 C.基层群众自治制度 D.民族区域自治制度");
        check(r.found && !r.isPoint && r.formatted.find("答案：A") != std::string::npos, "exact-priority", r.formatted);
    }
    // 22) 未命中拒答：完全无关的内容不应返回解析
    {
        const auto r = daofa::kbLookup("量子力学波函数坍缩");
        check(!r.found, "point-notfound", r.formatted);
    }

    // 23) 用户给题（含选项）：答案在前、解析在后
    {
        const std::string a = daofa::askAI("我国的根本政治制度是（ ）A.人民代表大会制度 B.社会主义制度 C.基层群众自治制度 D.民族区域自治制度");
        const size_t pAns = a.find("答案："), pExp = a.find("解析：");
        check(pAns != std::string::npos && pExp != std::string::npos && pAns < pExp,
              "answer-then-explain", a.substr(0, 80));
    }
    // 24) 明确要求解析：只给解析，不给答案（解析为详细解析）
    {
        const std::string a = daofa::askAI("解析：我国的根本政治制度是____");
        check(a.find("答案：") == std::string::npos &&
              a.find("解析：") != std::string::npos &&
              a.size() > 100, "parse-only-question", a.substr(0, 80));
    }
    // 25) 明确要求讲解知识点：只给解析，不给主题标题和答案
    {
        const std::string a = daofa::askAI("讲解一下法治精神");
        check(a.find("答案：") == std::string::npos &&
              a.find("[知识点]") == std::string::npos && a.size() > 80,
              "parse-only-point", a.substr(0, 80));
    }
    // 26) 开放问法也算题目：先答案要点，再解析
    {
        const std::string a = daofa::askAI("为什么说改革开放是强国之路");
        const size_t pAns = a.find("答案："), pExp = a.find("解析：");
        check(pAns != std::string::npos && pExp != std::string::npos && pAns < pExp,
              "open-question", a.substr(0, 80));
    }
    // 27) 单纯概念：不给答案，只给知识点解析
    {
        const std::string a = daofa::askAI("法治精神");
        check(a.find("答案：") == std::string::npos &&
              a.find("[知识点]") != std::string::npos, "concept-no-answer", a.substr(0, 80));
    }

    // 28) 填空题（下划线）：只给解析，不给答案；解析为详细解析
    {
        const std::string a = daofa::askAI("我国宪法的核心价值追求是____");
        check(a.find("[填空]") != std::string::npos &&
              a.find("答案：") == std::string::npos &&
              a.find("解析：") != std::string::npos &&
              a.size() > 100, "fillin-no-answer", a.substr(0, 80));
    }
    // 29) 判断题：给对错（答案：对/错），不给 ABCD
    {
        const std::string a = daofa::askAI("宪法具有最高的法律效力，是其他法律的立法基础和立法依据");
        check(a.find("[判断]") != std::string::npos &&
              a.find("答案：对") != std::string::npos &&
              a.find("解析：") != std::string::npos,
              "judge-right-wrong", a.substr(0, 80));
    }
    // 30) 选择题：用户贴了 ABCD 选项才给答案字母；只给题干/下划线只给解析
    {
        const std::string a = daofa::askAI("我国的根本政治制度是（ ）A.人民代表大会制度 B.社会主义制度 C.基层群众自治制度 D.民族区域自治制度");
        check(a.find("答案：A") != std::string::npos && a.find("解析：") != std::string::npos,
              "choice-letters", a.substr(0, 80));
        const std::string b = daofa::askAI("我国的根本政治制度是____");
        check(b.find("答案：") == std::string::npos && b.find("解析：") != std::string::npos &&
              b.find("[解析]") != std::string::npos && b.find("[单选]") == std::string::npos,
              "stem-no-opts-explain", b.substr(0, 80));
    }

    // 31) 用户喜好：自动记录命中主题、生成「猜你想搜」、可持久化
    {
        daofa::clearKbPreferences();
        const std::string def = daofa::kbSuggestQuery();
        check(!def.empty(), "pref-default", def);

        const std::string q = "请你谈谈对法治精神的理解";
        const std::string answer = daofa::askAI(q);
        check(!daofa::isError(answer), "pref-ask", answer.substr(0, 60));
        check(daofa::kbPreferenceCount() == 1, "pref-count",
              "n=" + std::to_string(daofa::kbPreferenceCount()));
        const auto prefs = daofa::kbPreferences();
        check(!prefs.empty() && prefs[0].topic.find("法治精神") != std::string::npos,
              "pref-topic", prefs.empty() ? std::string() : prefs[0].topic);
        // 「猜你想搜」不来自历史记录：提问前后推荐保持一致（取自知识点库主题）
        const std::string sugBefore = daofa::kbSuggestQuery();
        check(!sugBefore.empty(), "pref-suggest-nonempty", sugBefore);
        daofa::recordKbInterest(q);   // 同键再问一次，频次 +1
        const std::string sugAfter = daofa::kbSuggestQuery();
        check(sugAfter == sugBefore, "pref-suggest-not-history",
              sugBefore + " -> " + sugAfter);
        const auto again = daofa::kbPreferences();
        check(!again.empty() && again[0].count == 2, "pref-repeat",
              again.empty() ? std::string() : std::to_string(again[0].count));

        const char* prefPath = "build/pref_test.tsv";
        check(daofa::saveKbPreferences(prefPath), "pref-save", prefPath);
        daofa::clearKbPreferences();
        check(daofa::loadKbPreferences(prefPath), "pref-load", prefPath);
        check(daofa::kbPreferenceCount() == 1, "pref-reload",
              "n=" + std::to_string(daofa::kbPreferenceCount()));
        daofa::clearKbPreferences();
        std::remove(prefPath);
    }

    std::printf("\n%d failures\n", g_fail);
    return g_fail ? 1 : 0;
}
