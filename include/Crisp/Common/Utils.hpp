#pragma once

#include <string>
#include <cstring>

/**
 * @brief Compare two hierarchical domain strings separated by "::".
 *
 * This function compares two strings representing hierarchical domains
 * (e.g., "body_1::geometry") and returns true if their initial domains match.
 * If one string is shorter, it is considered equal as long as all its domains
 * match the corresponding initial domains of the longer string.
 *
 * Example:
 * @code
 * domainCompare("body_1::geometry", "body_1::geometry::visual"); // returns true
 * domainCompare("body_1::geometry", "body_2::geometry");         // returns false
 * @endcode
 *
 * @param a First domain string.
 * @param b Second domain string.
 * @return true if the initial domains match, false otherwise.
 */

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