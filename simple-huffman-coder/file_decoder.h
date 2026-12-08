/*
E 模块：读取 C 的码表和 D 的 .huf 文件，解码并还原原文。

调用方式：#include "file_decoder.h"
    std::string error;
    bool ok = huffman::decode_from_files(
        "f1_code.txt", "f1_result.huf", "f1_reconstruct.txt", error);
接入 A 的菜单：actions.decode = huffman::decode_from_files;
调用方提供文件路径。返回值表示解码是否完成，error 参数保留给菜单接口。

解码规则：
    D 的 .huf 没有文件头，从每个字节的高位读到低位。
    只读 sum(频度 × 码长) 个有效位，末字节的补零不算正文。
    走到叶子就写出对应字节并回到根。输出按二进制写入，保留原始换行。
*/

#ifndef HUFFMAN_FILE_DECODER_H
#define HUFFMAN_FILE_DECODER_H

#include "code_table_format.h"

#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

namespace huffman {

inline bool decode_from_files(const std::string& code_path,
                              const std::string& binary_path,
                              const std::string& output_path,
                              std::string& error_message) {
    error_message.clear();
    std::ifstream table(code_path);
    bool numeric_ids;
    if (!read_code_table_header(table, numeric_ids)) {
        return false;
    }

    struct Node {
        int child[2] = {-1, -1};
        int byte_id = -1;
    };
    std::vector<Node> tree(1);
    std::uint64_t bits_left = 0;
    std::string line;
    while (std::getline(table, line) && !is_source_bytes_marker(line)) {
        std::istringstream row(line);
        std::string character, code;
        std::uint64_t frequency;
        if (!(row >> character >> frequency >> code)) {
            continue;
        }
        const int byte_id = code_table_byte(character, numeric_ids);
        if (byte_id < 0) {
            return false;
        }
        bits_left += frequency * code.size();
        int node = 0;
        for (char digit : code) {
            const int bit = digit == '1';
            int next = tree[node].child[bit];
            if (next == -1) {
                next = static_cast<int>(tree.size());
                tree[node].child[bit] = next;
                tree.emplace_back();
            }
            node = next;
        }
        tree[node].byte_id = byte_id;
    }
    std::ifstream compressed(binary_path, std::ios::binary);
    if (table.bad() || !compressed) {
        return false;
    }

    std::ofstream output(output_path, std::ios::binary);
    int node = 0;
    char ch;
    while (output && bits_left != 0 && compressed.get(ch)) {
        const auto byte = static_cast<unsigned char>(ch);
        for (int shift = 7; shift >= 0 && bits_left != 0; --shift, --bits_left) {
            const int bit = (byte >> shift) & 1;
            node = tree[node].child[bit];
            if (node == -1) {
                return false;
            }
            if (tree[node].byte_id >= 0) {
                const auto decoded = static_cast<unsigned char>(tree[node].byte_id);
                output.write(reinterpret_cast<const char*>(&decoded), 1);
                node = 0;
            }
        }
    }

    output.close();
    return bits_left == 0 && static_cast<bool>(output);
}

}

#endif
