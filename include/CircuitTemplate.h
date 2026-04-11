#ifndef XYCESOLVER_CIRCUIT_TEMPLATE_H
#define XYCESOLVER_CIRCUIT_TEMPLATE_H

#include <map>
#include <string>

namespace XyceSolver {

class CircuitTemplate {
public:
    bool loadFromFile(const std::string& filePath, std::string& errorMessage);

    std::string instantiate(
        const std::map<std::string, std::string>& parameters,
        std::string& errorMessage
    ) const;

private:
    std::string netlistText_;
    std::string sourcePath_;
};

} // namespace XyceSolver

#endif // XYCESOLVER_CIRCUIT_TEMPLATE_H
