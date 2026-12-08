// 统一入口：连接 A 的界面、B 的编码、C 的码表、D 的压缩和 E 的解码。
// B 的模板定义目前位于 .cpp，故在此包含；编译时不要再单独编译 HuffTree.cpp。
#define HUFFMAN_LIBRARY_ONLY
#include "HuffTree.cpp"
#undef HUFFMAN_LIBRARY_ONLY

#include "cli.h"
#include "code_table_format.h"
#include "file_encoder.h"
#include "file_decoder.h"

#include <algorithm>
#include <chrono>
#include <climits>
#include <filesystem>
#include <memory>
#include <process.h>
#include <stdexcept>

namespace fs = std::filesystem;
static fs::path module_path;

// B 的权值为 int，码字缓冲区为100字节，调用前检查相应边界。
static int tree_depth(HuffNode<char>* node) {
    if (!node || (!node->left && !node->right)) return 0;
    return 1 + (std::max)(tree_depth(node->left), tree_depth(node->right));
}

static void free_tree(HuffTree<char>* tree) {
    if (tree) {
        deleteHuffTree(tree->getRoot());
        delete tree;
    }
}

// 临时目录在函数结束时清理；只删除本次新建目录中的中间 TSV。
struct TempTable {
    fs::path dir;
    ~TempTable() {
        std::error_code ignored;
        fs::remove(dir / "b_to_c.tsv", ignored);
        fs::remove(dir, ignored);
    }
};

static bool generate_code_table(const huffman::TextStats& stats,
                                const std::string& output,
                                std::string& error) {
    error.clear();
    try {
        if (stats.bytes.size() > INT_MAX) {
            error = "文件过大，超过 B 模块 int 权值的范围。";
            return false;
        }
        if (!fs::is_regular_file(module_path)) {
            error = "找不到 module.py，请将它放在程序旁边。";
            return false;
        }

        std::memset(char_code, 0, sizeof(char_code));
        std::unique_ptr<HuffTree<char>, decltype(&free_tree)> tree(
            HuffmanBuild<char>(stats.frequency), free_tree);
        if (tree) {
            if (tree_depth(tree->getRoot()) >= 100) {
                error = "码字超过 B 模块缓冲区长度。";
                return false;
            }
            char temp[100] = {};
            HuffmanCode<char>(tree->getRoot(), temp, 0);
            // 按 C、D 的约定，单字符文件统一使用码字0。
            if (!tree->getRoot()->left && !tree->getRoot()->right) {
                const auto ch = static_cast<unsigned char>(tree->getRoot()->val);
                std::strcpy(char_code[ch], "0");
            }
        }

        const fs::path output_path = fs::absolute(output);
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        const fs::path temp_dir = output_path.parent_path() /
            (".huffman-temp-" + std::to_string(stamp));
        if (!fs::create_directory(temp_dir)) {
            error = "无法创建临时目录。";
            return false;
        }
        TempTable temp{temp_dir};
        const fs::path input_path = temp.dir / "b_to_c.tsv";
        std::ofstream table(input_path, std::ios::binary);
        table << "byte_id\tfrequency\tcode\n";
        for (int ch = 0; ch < 256; ++ch) {
            if (stats.frequency[ch] != 0) {
                table << ch << '\t' << stats.frequency[ch] << '\t'
                      << char_code[ch] << '\n';
            }
        }
        table.close();
        if (!table) {
            error = "写入 B 到 C 的中间文件失败。";
            return false;
        }

        // 直接启动 Python，不经命令解释器，路径中的 & 等字符不会作为命令执行。
        // Windows spawn 的参数需要对含空格路径加引号；文件路径不能含双引号。
        const std::wstring script = L"\"" + module_path.wstring() + L"\"";
        const std::wstring input = L"\"" + input_path.wstring() + L"\"";
        const std::wstring target = L"\"" + output_path.wstring() + L"\"";
        const wchar_t* args[] = {L"python", L"-X", L"utf8", script.c_str(),
            L"--input", input.c_str(), L"--output", target.c_str(), nullptr};
        const auto result = _wspawnvp(_P_WAIT, L"python", args);
        if (result != 0) {
            error = result == -1 ? "无法启动 Python，请安装 Python 3 并加入 PATH。"
                                 : "C 模块执行失败，请查看上方提示。";
            return false;
        }
        std::ofstream appendix(output_path, std::ios::binary | std::ios::app);
        appendix << '\n' << huffman::source_bytes_marker << '\n';
        const char hex[] = "0123456789ABCDEF";
        std::size_t column = 0;
        for (unsigned char byte : stats.bytes) {
            appendix.put(hex[byte >> 4]);
            appendix.put(hex[byte & 15]);
            if (++column == 32) {
                appendix.put('\n');
                column = 0;
            }
        }
        if (column != 0) appendix.put('\n');
        appendix.close();
        if (!appendix) {
            error = "未能保存原文顺序，请重新生成码表。";
            return false;
        }
        return true;
    } catch (const std::exception& exception) {
        error = std::string("生成码表失败：") + exception.what();
        return false;
    }
}

int main(int argc, char* argv[]) {
    // 优先从程序旁寻找 C 模块，也允许在源文件目录直接运行。
    module_path = fs::absolute(argc > 0 ? argv[0] : "huffman.exe").parent_path()
                  / "module.py";
    if (!fs::exists(module_path)) module_path = fs::absolute("module.py");

    huffman::CliActions actions;
    actions.code_table = generate_code_table;
    actions.compress = huffman::compress_from_code_table;
    actions.decode = huffman::decode_from_files;
    huffman::run_cli(actions);
    return 0;
}
