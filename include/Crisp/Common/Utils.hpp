#pragma once

#include <string>
#include <cstring>

// Compare two string by theire domain seperated with "::"
// when one string is shorter it is enough if the domains match
// body_1::geometry is equal to body_1::geometry::visual
bool domainCompare(const std::string& a, const std::string& b) {
    size_t i = 0;
    size_t minLen = std::min(a.size(), b.size());

    // Compare character by character
    while (i < minLen && a[i] == b[i]) {
        ++i;
    }

    // Both fully matched
    if (i == a.size() && i == b.size()) return true;

    // Check if one string ends and the other continues with "::"
    auto endsWithDoubleColon = [](const std::string& s, size_t pos) -> bool {
        return s.size() >= pos + 2 && s[pos] == ':' && s[pos + 1] == ':';
    };

    if (i == a.size() && endsWithDoubleColon(b, i)) return true;
    if (i == b.size() && endsWithDoubleColon(a, i)) return true;

    return false;
}