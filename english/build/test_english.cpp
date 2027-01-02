// 英语智能体离线知识库回归测试（复用 include/daofa_ai.h，纯离线，不链接 libcurl）
// 从项目根目录运行：test_english.exe
#include "daofa_ai.h"
#include <cstdio>
#include <fstream>
#include <string>

static int g_fail = 0;
static void check(bool ok, const char* name, const std::string& got) {
    if (ok) std::printf("PASS  %s\n", name);
    else { std::printf("FAIL  %s  => [%s]\n", name, got.c_str()); ++g_fail; }
}

int main() {
    const bool okB = daofa::loadKnowledgeBase("english/knowledge/questions/english_bank.json");
    const bool okP = daofa::loadKnowledgePoints("english/knowledge/points/english_points.json");
    check(okB && daofa::kbSize() == 332, "load-bank", std::to_string(daofa::kbSize()));
    check(okP && daofa::kbPointCount() == 409, "load-points", std::to_string(daofa::kbPointCount()));
    if (!okB || !okP) return 2;

    // 1) 带选项的单选题：先给答案再给解析
    {
        const std::string q =
            "下列哪个字母是元音字母？\nA.B\nB.C\nC.D\nD.G";
        const std::string a = daofa::askAI(q);
        check(a.find("答案：A") != std::string::npos && a.find("解析：") != std::string::npos,
              "choice-with-options", a);
    }
    // 2) 下划线、无选项：只给解析，不给答案字母、不标单选题
    {
        const std::string q = "I ____ a student, and my friends ____ in Class One.";
        const std::string a = daofa::askAI(q);
        check(a.find("解析：") != std::string::npos && a.find("答案：") == std::string::npos &&
              a.find("单选题") == std::string::npos, "blank-only-explanation", a);
    }
    // 3) 判断题：给对/错
    {
        const std::string q = "以不发音的字母 e 结尾的开音节中，前面的元音字母通常读字母本身音。";
        const std::string a = daofa::askAI(q);
        check(a.find("答案：对") != std::string::npos,
              "judge-answer", a);
    }
    // 4) 知识点模糊检索
    for (const char* kw : {"虚拟语气", "音位", "严复", "自然拼读", "形合与意合", "高低语境"}) {
        const std::string a = daofa::askAI(std::string("请详细解析：") + kw);
        check(a.find("解析") != std::string::npos && a.size() > 80,
              (std::string("point-") + kw).c_str(), a);
    }
    // 5) 别名短问法
    {
        const auto r = daofa::kbLookup("下列哪个字母是元音字母");
        check(r.found, "alias-short", r.formatted);
    }
    // 6) 未收录
    {
        const auto r = daofa::kbLookup("如何用Python写一个贪吃蛇游戏");
        check(!r.found, "notfound", r.formatted);
    }

    // 7) 判断题全量往返一致（100% 正确）
    {
        int total = 0, bad = 0;
        // 从内嵌题库逐行读取 J 题（与 C++ 引擎同源数据）
        std::ifstream f("english/knowledge/questions/english_bank.txt");
        std::string line;
        while (std::getline(f, line)) {
            if (line.empty() || line[0] == '#') continue;
            const auto p1 = line.find('|');
            if (p1 == std::string::npos || line.substr(0, p1) != "J") continue;
            const auto p2 = line.find('|', p1 + 1);
            const auto p3 = line.find('|', p2 + 1);
            const std::string stem = line.substr(p1 + 1, p2 - p1 - 1);
            const std::string ans = line.substr(p3 + 1, line.find('|', p3 + 1) - p3 - 1);
            const std::string got = daofa::askAI(stem);
            const bool ok = got.find(ans) != std::string::npos;
            if (!ok) { ++bad; std::printf("  JUDGE BAD: %s | expect=%s | got=%s\n", stem.c_str(), ans.c_str(), got.c_str()); }
            ++total;
        }
        check(total == 16 && bad == 0, "judge-all",
              "total=" + std::to_string(total) + " bad=" + std::to_string(bad));
    }

    std::printf("\n失败数: %d\n", g_fail);
    return g_fail ? 1 : 0;
}
