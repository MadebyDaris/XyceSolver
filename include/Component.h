#ifndef XYCESOLVER_COMPONENT_H
#define XYCESOLVER_COMPONENT_H

#include <map>
#include <string>
#include <vector>

namespace XyceSolver {

enum class ComponentKind {
    Source,
    Passive,
    Semiconductor,
    Subcircuit,
    Unknown
};

struct Component {
    std::string instanceName;
    ComponentKind kind = ComponentKind::Unknown;
    std::string modelOrSubtype;
    std::vector<std::string> nodes;
    std::map<std::string, std::string> characteristics;
    bool recognizedSubcircuit = false;
    std::string recognizedSubcircuitName;
    std::string recognizedSubcircuitFile;
    std::string sourceFile;
    int lineNumber = 0;
};

std::string toString(ComponentKind kind);

bool traceComponentsInNetlist(
    const std::string& netlistPath,
    std::vector<Component>& components,
    std::string& errorMessage
);

} // namespace XyceSolver

#endif // XYCESOLVER_COMPONENT_H
