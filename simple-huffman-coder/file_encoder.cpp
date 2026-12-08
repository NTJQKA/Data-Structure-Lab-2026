#include "file_encoder.h"
#include "code_table_format.h"

#include <array>
#include <charconv>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <sstream>

namespace huffman {

static_assert(CHAR_BIT == 8, "Huffman files require 8-bit bytes");

/*
D 模块：将原文按哈夫曼码表编码并输出为二进制文件。

直接使用 A 的统计结果和 B 的码表：
huffman::encode_to_file(stats.bytes, char_code, "f1_result.huf", errMsg);

bytes 按原文顺序保存所有字节（包括空格、回车和换行）。
codes[b] 是字节 b 的码字，以 '\0' 结尾，每个字符为 '0' 或 '1'。

.huf 文件只包含连续的哈夫曼编码数据。每个字节从高位到低位排列，
末尾不足 8 位时在低位补 0。E 可根据 C 的频度和码长计算有效位数。
空原文生成 0 字节文件。仅含一种字节时，码表应按 C 的约定使用 "0"。

自测：实验 f1.txt 由当前 B 的码表生成 35 个有效位，
输出文件的 5 个字节应为 CF 67 BA 49 C0（十六进制）。
*/
bool encode_to_file(const std::vector<unsigned char>& bytes,
                    const char (&codes)[256][100],
                    const std::string& output_path,
                    std::string& error_message) {
    error_message.clear();

    // 1. 检查原文涉及的码字，并缓存它们的长度（有效长度为 1~99）。
    // 长度为 0 表示该字节尚未检查。这样每种字节只需检查一次。
    // 先验证码表再打开文件，避免发现无效码字时已经覆盖了输出文件。
    std::size_t code_lengths[256] = {};
    for (unsigned char byte : bytes) {
        if (code_lengths[byte] != 0) {
            continue;
        }

        const char (&code)[100] = codes[byte];
        std::size_t length = 0;
        while (length < sizeof(code) && (code[length] == '0' || code[length] == '1')) {
            ++length;
        }
        // 空串、缺少 '\0' 或含有其他字符的码字均无效。
        if (length == 0 || length == sizeof(code) || code[length] != '\0') {
            error_message = "字节 " + std::to_string(static_cast<unsigned int>(byte))
                            + " 的哈夫曼码字无效或缺失";
            return false;
        }
        code_lengths[byte] = length;
    }

    // 2. 以二进制模式打开输出文件。binary 保证 0x0A 等字节原样写入，
    // 避免 Windows 文本模式的换行转换；trunc 会清空同名文件的旧内容。
    std::ofstream output(output_path, std::ios::binary | std::ios::trunc);
    if (!output) {
        error_message = "无法打开压缩输出文件：" + output_path;
        return false;
    }

    // 3. 逐位打包。unsigned char 保存一个字节（8 bit），其值为 0~255。
    // bits_used 记录当前缓冲区内已有多少个有效位。攒够 8 位便写出一个字节。
    unsigned char buffer = 0;
    unsigned int bits_used = 0;

    // 外层按原文顺序遍历字节，内层按顺序遍历该字节对应的每一位码字。
    for (unsigned char byte : bytes) {
        for (std::size_t i = 0; i < code_lengths[byte]; ++i) {
            // '0' 和 '1' 是字符，减去 '0' 后得到数值 0 或 1。
            const unsigned int bit = static_cast<unsigned int>(codes[byte][i] - '0');

            // 左移 1 位为新 bit 腾出最低位，再用按位或将 bit 放进去。
            // 例如 buffer = 00000110，bit = 1，得到 00001101。
            // 随着后续比特进入，最先写入的比特最终位于字节的最高位。
            buffer = static_cast<unsigned char>((buffer << 1) | bit);
            ++bits_used;

            if (bits_used == 8) {
                // write 接收原始内存地址和要写入的字节数。
                // 通过 char* 查看 buffer 的内存，参数 1 表示写入一个完整字节。
                // 因此 0x00、0x0A、0xFF 等所有字节都能原样写进文件。
                output.write(reinterpret_cast<const char*>(&buffer), 1);
                if (!output) {
                    error_message = "压缩文件写入失败：" + output_path;
                    return false;
                }

                // 当前字节已经写入，清空缓冲区，继续收集下一组 8 位。
                buffer = 0;
                bits_used = 0;
            }
        }
    }

    // 4. 处理最后不足 8 位的部分。向左移动剩余空位数，在低位补 0。
    // 例如最后剩下 101（3 位），左移 8-3=5 位，得到 10100000（0xA0）。
    // bits_used 为 0 时，前面的数据已恰好写满整字节，无需再写补位字节。
    if (bits_used != 0) {
        buffer = static_cast<unsigned char>(buffer << (8 - bits_used));
        output.write(reinterpret_cast<const char*>(&buffer), 1);
    }

    // ofstream 本身还有 I/O 缓冲区。close() 会将待写数据刷入文件并关闭它。
    // 再检查流状态，确保包括末字节和最后一次刷新在内的所有写入都成功。
    output.close();
    if (!output) {
        error_message = "压缩文件写入或关闭失败：" + output_path;
        return false;
    }
    return true;
}

bool compress_from_code_table(const std::string& code_path,
                              const std::string& output_path,
                              std::string& report,
                              std::string& error_message) {
    report.clear();
    error_message.clear();
    std::error_code path_error;
    if (code_path == output_path || std::filesystem::equivalent(code_path, output_path, path_error)) {
        error_message = "码表和压缩文件应使用不同路径";
        return false;
    }

    std::ifstream table(code_path, std::ios::binary);
    if (!table) {
        error_message = "无法打开码表文件：" + code_path;
        return false;
    }

    std::string line;
    bool numeric_ids;
    if (!read_code_table_header(table, numeric_ids)) {
        error_message = "码表表头格式无效：" + code_path;
        return false;
    }

    char codes[256][100] = {};
    std::array<std::uint64_t, 256> remaining{};
    long double encoded_bits = 0;
    std::size_t line_number = 1;
    bool has_source_bytes = false;

    while (std::getline(table, line)) {
        ++line_number;
        if (is_source_bytes_marker(line)) {
            has_source_bytes = true;
            break;
        }
        if (line.empty() || line == "\r") {
            continue;
        }

        std::istringstream row(line);
        std::uint64_t frequency;
        std::string character, code, extra;
        const std::string location = "码表第 " + std::to_string(line_number) + " 行";

        // 三列数据都不包含空白，流提取运算符 >> 可以依次读取它们。
        if (!(row >> character >> frequency >> code) || (row >> extra)) {
            error_message = location + " 的格式无效";
            return false;
        }
        const int byte_id = code_table_byte(character, numeric_ids);
        if (byte_id < 0) {
            error_message = location + " 的字符格式无效";
            return false;
        }
        if (frequency == 0 || codes[byte_id][0] != '\0') {
            error_message = location + " 的频数无效或字符重复";
            return false;
        }
        if (code.size() >= sizeof(codes[byte_id]) || code.find_first_not_of("01") != std::string::npos) {
            error_message = location + " 的哈夫曼码字无效或过长";
            return false;
        }

        // 复制码字及字符串结尾的 '\0'，保持与 B 的二维字符数组兼容。
        std::memcpy(codes[byte_id], code.c_str(), code.size() + 1);
        remaining[byte_id] = frequency;
        encoded_bits += static_cast<long double>(frequency) * code.size();
    }

    if (table.bad()) {
        error_message = "读取码表文件失败：" + code_path;
        return false;
    }
    if (!has_source_bytes) {
        error_message = "此码表未保存原文顺序，请用原文重新运行第 1 步生成新版码表。";
        return false;
    }

    std::vector<unsigned char> bytes;
    while (std::getline(table, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.size() % 2 != 0) {
            error_message = "码表中的原文数据不完整。";
            return false;
        }
        for (std::size_t i = 0; i < line.size(); i += 2) {
            unsigned int byte = 0;
            const char* begin = line.data() + i;
            const auto parsed = std::from_chars(begin, begin + 2, byte, 16);
            if (parsed.ec != std::errc{} || parsed.ptr != begin + 2 || remaining[byte] == 0) {
                error_message = "码表中的原文数据与字符频数不一致。";
                return false;
            }
            --remaining[byte];
            bytes.push_back(static_cast<unsigned char>(byte));
        }
    }
    if (table.bad()) {
        error_message = "读取码表中的原文数据失败。";
        return false;
    }
    for (auto count : remaining) {
        if (count != 0) {
            error_message = "码表中的原文数据不完整。";
            return false;
        }
    }
    table.close();

    if (!encode_to_file(bytes, codes, output_path, error_message)) {
        return false;
    }

    // 按 C 已约定的理论压缩比公式生成 CLI 的 report。
    // 原始位数 = 原文字节数 * 8，压缩位数采用实际码字长度（不含补齐位）。
    if (bytes.empty()) {
        report = "原文为空，压缩比无定义";
    } else {
        const long double ratio = encoded_bits / (8.0L * bytes.size());
        std::ostringstream formatted;
        formatted << "理论压缩比：" << std::fixed << std::setprecision(4) << ratio * 100 << '%';
        report = formatted.str();
    }
    return true;
}

}  // namespace huffman
