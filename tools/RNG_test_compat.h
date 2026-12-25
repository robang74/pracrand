#ifndef PRACTRAND_RNG_TEST_COMPAT_H
#define PRACTRAND_RNG_TEST_COMPAT_H

/*
 * Small C++11 compatibility helpers for code ported from the C++23 branch.
 * The println replacement intentionally supports only the plain "{}"
 * replacement fields used by RNG_test; it is not a general std::format
 * implementation and does not support format specifications.
 */

#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>

namespace PractRand_CXX11 {

inline void append_print_format(std::string &out, const char *format)
{
	if (format) out.append(format);
}

template <typename T, typename... Args>
inline void append_print_format(std::string &out, const char *format,
		const T &value, const Args&... args)
{
	if (!format) return;
	const char *marker = std::strstr(format, "{}");
	if (!marker) {
		out.append(format);
		return;
	}
	out.append(format, static_cast<std::size_t>(marker - format));
	std::ostringstream value_stream;
	value_stream << value;
	out += value_stream.str();
	append_print_format(out, marker + 2, args...);
}

template <typename... Args>
inline void println(std::FILE *stream, const char *format,
		const Args&... args)
{
	std::string line;
	append_print_format(line, format, args...);
	line.push_back('\n');
	if (!stream) stream = stdout;
	std::fwrite(line.data(), 1, line.size(), stream);
}

template <typename... Args>
inline void println(const char *format, const Args&... args)
{
	println(stdout, format, args...);
}

inline bool parse_number(const char *text, int &value)
{
	if (!text || !*text) return false;
	errno = 0;
	char *end = NULL;
	const long parsed = std::strtol(text, &end, 10);
	if (errno == ERANGE || end == text || *end != '\0' ||
			parsed < INT_MIN || parsed > INT_MAX)
		return false;
	value = static_cast<int>(parsed);
	return true;
}

inline bool parse_number(const char *text, double &value)
{
	if (!text || !*text) return false;
	errno = 0;
	char *end = NULL;
	const double parsed = std::strtod(text, &end);
	if (errno == ERANGE || end == text || *end != '\0' ||
			!std::isfinite(parsed))
		return false;
	value = parsed;
	return true;
}

inline int hex_value(char c)
{
	if (c >= '0' && c <= '9') return c - '0';
	if (c >= 'a' && c <= 'f') return c - 'a' + 10;
	if (c >= 'A' && c <= 'F') return c - 'A' + 10;
	return -1;
}

/* Parse a hexadecimal value (optional 0x prefix) that fits in 128 bits. */
inline bool parse_seed(const char *text, std::uint64_t &low,
		std::uint64_t &high)
{
	if (!text) return false;
	if (text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) text += 2;
	if (!*text) return false;

	std::uint64_t parsed_low = 0;
	std::uint64_t parsed_high = 0;
	for (; *text; ++text) {
		const int digit = hex_value(*text);
		if (digit < 0 || (parsed_high >> 60)) return false;
		parsed_high = (parsed_high << 4) | (parsed_low >> 60);
		parsed_low = (parsed_low << 4) | static_cast<std::uint64_t>(digit);
	}
	low = parsed_low;
	high = parsed_high;
	return true;
}

} // namespace PractRand_CXX11

#endif // PRACTRAND_RNG_TEST_COMPAT_H

