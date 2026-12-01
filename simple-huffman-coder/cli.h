#ifndef HUFFMAN_CLI_H
#define HUFFMAN_CLI_H

#include <iostream>
#include <string>
#include "text_statistics.h"

namespace huffman {

/*
命令行界面使用说明

调用方式：
先创建 huffman::CliActions actions，再给对应成员赋上操作函数。
huffman::run_cli(actions);

actions 中需要接入三个操作函数：
code_table：生成并保存码表。
compress：压缩文件，并将压缩比说明写入 report。
decode：读取码表和压缩文件，还原原文。

各函数成功返回 true，失败返回 false，并将原因写入 error。
未接入的函数保持为空，界面会提示“该功能暂未接入”。
*/
struct CliActions {
    bool (*code_table)(const TextStats& stats, const std::string& output,
                       std::string& error) = nullptr;
    bool (*compress)(const TextStats& stats, const std::string& code_path,
                     const std::string& output, std::string& report,
                     std::string& error) = nullptr;
    bool (*decode)(const std::string& code_path, const std::string& binary_path,
                   const std::string& output, std::string& error) = nullptr;
};

// 整行读取，支持含空格及首尾带双引号的路径。
inline bool cli_read_path(const char* prompt, std::string& path) {
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, path)) {
            return false;
        }
        if (path.size() >= 2 && path.front() == '"' && path.back() == '"') {
            path = path.substr(1, path.size() - 2);
        }
        if (!path.empty()) {
            return true;
        }
        std::cout << "路径不能为空，请重新输入。\n";
    }
}

inline void cli_show_result(bool success, const std::string& output,
                            const std::string& error) {
    if (success) {
        std::cout << "已保存：" << output << '\n';
    } else {
        std::cout << "操作失败：" << (error.empty() ? "请检查输入文件。" : error)
                  << '\n';
    }
}

inline void run_cli(const CliActions& actions = CliActions{}) {
    std::cout << "******** 欢迎使用 Huffman 编码器 ********\n"
              << "使用说明：输入编号并回车，再按提示输入文件路径。\n"
              << "先生成码表，再使用相同原文和码表压缩；解码需要码表和压缩文件。\n"
              << "相对路径以程序运行目录为准，输出请使用新文件名。\n";

    std::string choice;
    while (true) {
        std::cout << "\n1. 生成码表（字符、次数、编码）\n"
                  << "2. 压缩文件并计算压缩比\n"
                  << "3. 解码还原文件\n"
                  << "4. 退出\n请选择（1-4）：";
        if (!std::getline(std::cin, choice) || choice == "4") {
            return;
        }

        std::string input, code_path, output, error;
        if (choice == "1" || choice == "2") {
            if ((choice == "1" && !actions.code_table) ||
                (choice == "2" && !actions.compress)) {
                std::cout << "该功能暂未接入。\n";
                continue;
            }
            if (!cli_read_path("原文路径：", input)) {
                return;
            }
            TextStats stats;
            if (!read_and_count(input, stats, error)) {
                std::cout << error << '\n';
                continue;
            }

            if (choice == "1") {
                if (!cli_read_path("码表输出路径（如 f1_code.txt）：", output)) {
                    return;
                }
                const bool success = actions.code_table(stats, output, error);
                cli_show_result(success, output, error);
            } else {
                if (!cli_read_path("已有码表路径：", code_path) ||
                    !cli_read_path("压缩输出路径（如 f1_result.huf）：", output)) {
                    return;
                }
                std::string report;
                const bool success =
                    actions.compress(stats, code_path, output, report, error);
                cli_show_result(success, output, error);
                if (success && !report.empty()) {
                    std::cout << report << '\n';
                }
            }
        } else if (choice == "3") {
            if (!actions.decode) {
                std::cout << "该功能暂未接入。\n";
                continue;
            }
            if (!cli_read_path("码表路径：", code_path) ||
                !cli_read_path("压缩文件路径：", input) ||
                !cli_read_path("还原输出路径（如 f1_reconstruct.txt）：", output)) {
                return;
            }
            const bool success = actions.decode(code_path, input, output, error);
            cli_show_result(success, output, error);
        } else {
            std::cout << "无效选项，请输入1、2、3或4。\n";
        }
    }
}

} // namespace huffman
#endif // HUFFMAN_CLI_H
