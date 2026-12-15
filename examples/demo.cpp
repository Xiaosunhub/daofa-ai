#define DAOFAI_PROGRESS(text) fprintf(stderr, "[daofa] %s\n", (text).c_str())

#include "daofa_ai.h"

#include <cstdio>
#include <iostream>
#include <string>

// 默认纯知识库模式：只查离线题库，不依赖 Ollama、不链接 libcurl。
// 命令行可传任意题干；命中即返回教材标准答案，未收录返回以 "daofa: " 开头的说明。
int main(int argc, char** argv) {
    std::string question;
    for (int i = 1; i < argc; ++i) {
        if (!question.empty()) question += ' ';
        question += argv[i];
    }
    if (question.empty()) question = "我国的根本政治制度是____";

    const std::string answer = daofa::askAI(question);
    std::cout << answer << std::endl;
    return daofa::isError(answer) ? 1 : 0;
}
