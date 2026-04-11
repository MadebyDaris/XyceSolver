#include "CircuitTemplate.h"

#include <fstream>
#include <sstream>

namespace XyceSolver {

bool CircuitTemplate::loadFromFile(const std::string& filePath, std::string& errorMessage) {
    std::ifstream in(filePath);
    if (!in.is_open()) {
        errorMessage = "Failed to open netlist template: " + filePath;
        return false;
    }

    std::ostringstream buffer;
    buffer << in.rdbuf();

    netlistText_ = buffer.str();
    sourcePath_ = filePath;

    return true;
}

std::string CircuitTemplate::instantiate(
    const std::map<std::string, std::string>& parameters,
    std::string& errorMessage
) const {
    if (netlistText_.empty()) {
        errorMessage = "Template not loaded before instantiate";
        return "";
    }

    std::string output = netlistText_;
    for (const auto& kv : parameters) {
        const std::string token = "{{" + kv.first + "}}";
        std::size_t pos = 0;
        while ((pos = output.find(token, pos)) != std::string::npos) {
            output.replace(pos, token.size(), kv.second);
            pos += kv.second.size();
        }
    }

    // Fail if unresolved placeholders remain.
    if (output.find("{{") != std::string::npos || output.find("}}") != std::string::npos) {
        errorMessage = "Unresolved parameter placeholders remain in netlist: " + sourcePath_;
        return "";
    }

    return output;
}

} // namespace XyceSolver
