#pragma once
#include <string>
#include <vector>
#include <cstdio>
#include <cctype>

namespace xg {

/// Format a numeric parameter for XG-X custom command.
/// Output: sign + value with 3 decimal places (e.g., "+100.500", "-003.250")
inline std::string formatParam(double val) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%+.3f", val);
    return std::string(buf);
}

/// Build a full XG-X custom command string.
/// Format: "CC, <id>[, <p1>, <p2>, <p3>]\r"
inline std::string buildCommand(int commandId,
                                double p1 = 0.0,
                                double p2 = 0.0,
                                double p3 = 0.0,
                                bool hasParams = false) {
    std::string cmd = "CC, " + std::to_string(commandId);
    if (hasParams) {
        cmd += ", " + formatParam(p1)
             + ", " + formatParam(p2)
             + ", " + formatParam(p3);
    }
    cmd += "\r";
    return cmd;
}

/// Parsed response from the XG-X controller.
struct Response {
    enum Type { ACK, ERROR, DATA, EMPTY } type = EMPTY;
    int errorCode = 0;              // valid when type == ERROR
    std::vector<double> values;     // valid when type == DATA
};

/// Parse a raw response string from the XG-X controller.
/// - "CC\r"              → ACK
/// - "ER, <code>\r"      → ERROR
/// - "v1, v2, v3, v4\r"  → DATA
inline Response parseResponse(const std::string& raw) {
    Response r;
    // Strip trailing \r\n and whitespace
    std::string s = raw;
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' '))
        s.pop_back();

    if (s.empty()) return r;

    if (s == "CC") {
        r.type = Response::ACK;
    } else if (s.substr(0, 3) == "ER,") {
        r.type = Response::ERROR;
        r.errorCode = std::atoi(s.c_str() + 3);
    } else {
        // Try to parse as comma-separated numbers
        r.type = Response::DATA;
        size_t pos = 0;
        while (pos < s.size()) {
            auto comma = s.find(',', pos);
            std::string token = s.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos);
            // trim
            size_t start = token.find_first_not_of(" ");
            if (start != std::string::npos) {
                token = token.substr(start);
                r.values.push_back(std::stod(token));
            }
            if (comma == std::string::npos) break;
            pos = comma + 1;
        }
        if (r.values.empty()) r.type = Response::EMPTY;
    }
    return r;
}

} // namespace xg
