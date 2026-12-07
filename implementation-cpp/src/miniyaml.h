#pragma once
#include "json.hpp"
#include <string>
#include <vector>
#include <cstdlib>
#include <cstdint>

namespace miniyaml {

namespace detail {

struct Line {
    int indent;
    std::string text;
};

inline std::string rstrip(const std::string& s) {
    size_t e = s.size();
    while (e > 0 && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r'))
        --e;
    return s.substr(0, e);
}

inline std::string strip(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r'))
        ++b;
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r'))
        --e;
    return s.substr(b, e - b);
}

inline nlohmann::json parse_quoted(const std::string& s, char q) {
    std::string out;
    size_t i = 1;
    for (; i < s.size(); ++i) {
        char c = s[i];
        if (q == '"' && c == '\\' && i + 1 < s.size()) {
            char n = s[++i];
            switch (n) {
                case 'n': out += '\n'; break;
                case 't': out += '\t'; break;
                case 'r': out += '\r'; break;
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                case '0': out += '\0'; break;
                default: out += n; break;
            }
            continue;
        }
        if (q == '\'' && c == '\'' && i + 1 < s.size() && s[i + 1] == '\'') {
            out += '\'';
            ++i;
            continue;
        }
        if (c == q)
            break;
        out += c;
    }
    return nlohmann::json(out);
}

inline bool parse_int(const std::string& s, long long& out) {
    if (s.empty())
        return false;
    size_t i = (s[0] == '+' || s[0] == '-') ? 1 : 0;
    if (i >= s.size())
        return false;
    for (size_t j = i; j < s.size(); ++j)
        if (s[j] < '0' || s[j] > '9')
            return false;
    errno = 0;
    char* end = nullptr;
    long long v = std::strtoll(s.c_str(), &end, 10);
    if (errno != 0 || end != s.c_str() + s.size())
        return false;
    out = v;
    return true;
}

inline bool parse_float(const std::string& s, double& out) {
    bool has_marker = false;
    for (char c : s)
        if (c == '.' || c == 'e' || c == 'E') {
            has_marker = true;
            break;
        }
    if (!has_marker)
        return false;
    errno = 0;
    char* end = nullptr;
    double v = std::strtod(s.c_str(), &end);
    if (end != s.c_str() + s.size() || errno != 0)
        return false;
    out = v;
    return true;
}

inline nlohmann::json parse_scalar(const std::string& raw) {
    std::string s = strip(raw);
    if (s.empty())
        return nlohmann::json(nullptr);
    if (s[0] == '"')
        return parse_quoted(s, '"');
    if (s[0] == '\'')
        return parse_quoted(s, '\'');

    size_t hash = std::string::npos;
    for (size_t i = 1; i < s.size(); ++i)
        if (s[i] == '#' && (s[i - 1] == ' ' || s[i - 1] == '\t')) {
            hash = i;
            break;
        }
    if (hash != std::string::npos)
        s = rstrip(s.substr(0, hash));
    if (s.empty())
        return nlohmann::json(nullptr);

    if (s == "true" || s == "True" || s == "TRUE")
        return nlohmann::json(true);
    if (s == "false" || s == "False" || s == "FALSE")
        return nlohmann::json(false);
    if (s == "null" || s == "Null" || s == "NULL" || s == "~")
        return nlohmann::json(nullptr);

    long long iv;
    if (parse_int(s, iv))
        return nlohmann::json(iv);
    double dv;
    if (parse_float(s, dv))
        return nlohmann::json(dv);
    return nlohmann::json(s);
}

inline std::string parse_key(const std::string& k) {
    std::string s = strip(k);
    if (s.size() >= 2 && (s.front() == '"' || s.front() == '\'') && s.back() == s.front())
        return s.substr(1, s.size() - 2);
    return s;
}

inline size_t find_sep(const std::string& t) {
    for (size_t i = 0; i < t.size(); ++i)
        if (t[i] == ':' && (i + 1 == t.size() || t[i + 1] == ' ' || t[i + 1] == '\t'))
            return i;
    return std::string::npos;
}

inline nlohmann::json parse_map(const std::vector<Line>& lines, size_t& pos, int base_indent) {
    nlohmann::json obj = nlohmann::json::object();
    while (pos < lines.size() && lines[pos].indent == base_indent) {
        const std::string& t = lines[pos].text;
        size_t sep = find_sep(t);
        if (sep == std::string::npos) {
            ++pos;
            continue;
        }
        std::string key = parse_key(t.substr(0, sep));
        std::string rest = strip(t.substr(sep + 1));
        ++pos;
        if (rest.empty()) {
            if (pos < lines.size() && lines[pos].indent > base_indent)
                obj[key] = parse_map(lines, pos, lines[pos].indent);
            else
                obj[key] = nlohmann::json(nullptr);
        } else {
            obj[key] = parse_scalar(rest);
        }
    }
    return obj;
}

}

inline nlohmann::json parse(const std::string& text) {
    std::vector<detail::Line> lines;
    size_t i = 0;
    while (i < text.size()) {
        size_t nl = text.find('\n', i);
        std::string line = text.substr(i, nl == std::string::npos ? std::string::npos : nl - i);
        i = (nl == std::string::npos) ? text.size() : nl + 1;

        int indent = 0;
        while (indent < (int)line.size() && line[indent] == ' ')
            ++indent;
        std::string body = detail::rstrip(line.substr(indent));
        if (body.empty() || body[0] == '#')
            continue;
        lines.push_back({indent, body});
    }
    if (lines.empty())
        return nlohmann::json::object();
    size_t pos = 0;
    return detail::parse_map(lines, pos, lines[0].indent);
}

}
