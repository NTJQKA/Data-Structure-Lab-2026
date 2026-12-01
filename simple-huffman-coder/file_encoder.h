#ifndef HUFFMAN_FILE_ENCODER_H
#define HUFFMAN_FILE_ENCODER_H

#include <string>
#include <vector>

namespace huffman {

struct TextStats;

// 将码字依次打包为二进制字节，从高位向低位排列，末尾在低位补 0。
// 成功时返回 true 并清空 error_message，失败时返回 false 并写入原因。
bool encode_to_file(const std::vector<unsigned char>& bytes,
                    const char (&codes)[256][100],
                    const std::string& output_path,
                    std::string& error_message);

// 适配 cli.h 的 CliActions::compress，使用 C 已生成的三列码表。
bool compress_from_code_table(const TextStats& stats,
                              const std::string& code_path,
                              const std::string& output_path,
                              std::string& report,
                              std::string& error_message);

}  // namespace huffman

#endif
