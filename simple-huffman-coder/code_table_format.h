#ifndef HUFFMAN_CODE_TABLE_FORMAT_H
#define HUFFMAN_CODE_TABLE_FORMAT_H

#include <charconv>
#include <sstream>
#include <string>
#include <system_error>

namespace huffman {

inline constexpr char source_bytes_marker[] = "# original_bytes_hex";

inline bool is_source_bytes_marker(const std::string& line) {
    return line == source_bytes_marker || line == std::string(source_bytes_marker) + '\r';
}

inline bool read_code_table_header(std::istream& input, bool& numeric_ids) {
    std::string line, first, frequency, code, extra;
    if (!std::getline(input, line)) {
        return false;
    }
    if (line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
        line.erase(0, 3);
    }
    std::istringstream header(line);
    if (!(header >> first >> frequency >> code) || (header >> extra)
        || frequency != "frequency" || code != "code") {
        return false;
    }
    numeric_ids = first == "byte_id";
    return numeric_ids || first == "character";
}

inline int code_table_byte(const std::string& field, bool numeric_ids) {
    if (!numeric_ids) {
        if (field.size() == 1) return static_cast<unsigned char>(field[0]);
        if (field == "\\t") return '\t';
        if (field == "\\n") return '\n';
        if (field == "\\r") return '\r';
        if (field.size() != 4 || field.compare(0, 2, "\\x") != 0) return -1;
    }

    const char* begin = field.data() + (numeric_ids ? 0 : 2);
    const char* end = field.data() + field.size();
    int value = 0;
    const auto parsed = std::from_chars(begin, end, value, numeric_ids ? 10 : 16);
    return parsed.ec == std::errc{} && parsed.ptr == end && value >= 0 && value <= 255
        ? value : -1;
}

} // namespace huffman

#endif
