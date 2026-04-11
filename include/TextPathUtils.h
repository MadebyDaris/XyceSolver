#ifndef XYCESOLVER_TEXT_PATH_UTILS_H
#define XYCESOLVER_TEXT_PATH_UTILS_H

#include <string>
#include <vector>

namespace XyceSolver {
namespace Utils {

std::string trim(const std::string& value);
std::string toLower(std::string value);
std::vector<std::string> splitWhitespace(const std::string& value);
std::string directoryName(const std::string& path);
std::string joinPath(const std::string& left, const std::string& right);
std::string stripDoubleQuotes(const std::string& value);

} // namespace Utils
} // namespace XyceSolver

#endif // XYCESOLVER_TEXT_PATH_UTILS_H
