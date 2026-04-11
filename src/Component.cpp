#include "Component.h"
#include "TextPathUtils.h"

#include <cctype>
#include <fstream>
#include <set>
#include <unordered_map>

namespace XyceSolver {

namespace {

enum class NetlistDirective {
    Include,
    Subckt,
    Other
};

NetlistDirective classifyDirective(const std::string& token) {
    const std::string lower = Utils::toLower(token);
    if (lower == ".include") {
        return NetlistDirective::Include;
    }
    if (lower == ".subckt") {
        return NetlistDirective::Subckt;
    }
    return NetlistDirective::Other;
}

bool looksLikeParamToken(const std::string& token) {
    return token.find('=') != std::string::npos;
}

void addNodesUntilParams(
    Component& component,
    const std::vector<std::string>& tokens,
    std::size_t startIndex,
    std::size_t maxCount
) {
    const std::size_t end = std::min(tokens.size(), startIndex + maxCount);
    for (std::size_t i = startIndex; i < end; ++i) {
        if (looksLikeParamToken(tokens[i])) {
            break;
        }
        component.nodes.push_back(tokens[i]);
    }
}

void fillTwoTerminal(
    Component& component,
    const std::vector<std::string>& tokens,
    ComponentKind kind,
    const std::string& valueKey
) {
    component.kind = kind;
    if (tokens.size() >= 3) {
        component.nodes = {tokens[1], tokens[2]};
    }
    if (tokens.size() >= 4) {
        component.modelOrSubtype = tokens[3];
        if (!valueKey.empty()) {
            component.characteristics[valueKey] = tokens[3];
        }
    }
}

void fillSemiconductor(Component& component, const std::vector<std::string>& tokens) {
    component.kind = ComponentKind::Semiconductor;
    addNodesUntilParams(component, tokens, 1, 5);
    if (tokens.size() >= 4) {
        component.modelOrSubtype = tokens.back();
    }
}

void fillSubcircuit(Component& component, const std::vector<std::string>& tokens) {
    component.kind = ComponentKind::Subcircuit;

    int modelIndex = static_cast<int>(tokens.size()) - 1;
    for (int i = static_cast<int>(tokens.size()) - 1; i >= 1; --i) {
        if (!looksLikeParamToken(tokens[static_cast<std::size_t>(i)])) {
            modelIndex = i;
            break;
        }
    }

    if (modelIndex >= 1 && static_cast<std::size_t>(modelIndex) < tokens.size()) {
        component.modelOrSubtype = tokens[static_cast<std::size_t>(modelIndex)];
        for (int i = 1; i < modelIndex; ++i) {
            component.nodes.push_back(tokens[static_cast<std::size_t>(i)]);
        }
    }
}

void classifyAndFillComponent(Component& component, const std::vector<std::string>& tokens) {
    if (tokens.empty()) {
        return;
    }

    const char kindChar = static_cast<char>(std::toupper(static_cast<unsigned char>(tokens[0][0])));
    component.instanceName = tokens[0];

    switch (kindChar) {
        case 'V':
        case 'I':
            fillTwoTerminal(component, tokens, ComponentKind::Source, "excitation");
            break;
        case 'R':
        case 'C':
        case 'L':
            fillTwoTerminal(component, tokens, ComponentKind::Passive, "value");
            break;
        case 'D':
        case 'M':
        case 'Q':
        case 'J':
            fillSemiconductor(component, tokens);
            break;
        case 'X':
            fillSubcircuit(component, tokens);
            break;
        default:
            component.kind = ComponentKind::Unknown;
            addNodesUntilParams(component, tokens, 1, tokens.size());
            break;
    }
}

void collectParamCharacteristics(Component& component, const std::vector<std::string>& tokens) {
    for (const auto& token : tokens) {
        const std::size_t eqPos = token.find('=');
        if (eqPos == std::string::npos || eqPos == 0 || eqPos + 1 >= token.size()) {
            continue;
        }
        component.characteristics[token.substr(0, eqPos)] = token.substr(eqPos + 1);
    }
}

bool parseOneFile(
    const std::string& filePath,
    std::set<std::string>& visitedFiles,
    std::unordered_map<std::string, std::string>& subcktDefinitions,
    std::vector<Component>& components,
    std::string& errorMessage
) {
    if (visitedFiles.count(filePath) > 0) {
        return true;
    }
    visitedFiles.insert(filePath);

    std::ifstream in(filePath);
    if (!in.is_open()) {
        errorMessage = "Failed to open netlist file: " + filePath;
        return false;
    }

    const std::string baseDir = Utils::directoryName(filePath);

    std::string line;
    int lineNumber = 0;
    while (std::getline(in, line)) {
        ++lineNumber;

        std::string clean = Utils::trim(line);
        if (clean.empty()) {
            continue;
        }
        if (clean[0] == '*' || clean[0] == ';' || clean[0] == '+') {
            continue;
        }

        std::vector<std::string> tokens = Utils::splitWhitespace(clean);
        if (tokens.empty()) {
            continue;
        }

        if (!tokens[0].empty() && tokens[0][0] == '.') {
            switch (classifyDirective(tokens[0])) {
                case NetlistDirective::Include: {
                    if (tokens.size() < 2) {
                        continue;
                    }
                    const std::string includePath = Utils::stripDoubleQuotes(Utils::trim(tokens[1]));
                    const std::string resolved = Utils::joinPath(baseDir, includePath);
                    if (!parseOneFile(resolved, visitedFiles, subcktDefinitions, components, errorMessage)) {
                        return false;
                    }
                    continue;
                }
                case NetlistDirective::Subckt:
                    if (tokens.size() >= 2) {
                        subcktDefinitions[Utils::toLower(tokens[1])] = filePath;
                    }
                    continue;
                case NetlistDirective::Other:
                default:
                    continue;
            }
        }

        if (tokens[0].empty()) {
            continue;
        }

        Component component;
        component.sourceFile = filePath;
        component.lineNumber = lineNumber;

        classifyAndFillComponent(component, tokens);
        collectParamCharacteristics(component, tokens);

        if (component.kind == ComponentKind::Subcircuit && !component.modelOrSubtype.empty()) {
            const auto it = subcktDefinitions.find(Utils::toLower(component.modelOrSubtype));
            if (it != subcktDefinitions.end()) {
                component.recognizedSubcircuit = true;
                component.recognizedSubcircuitName = component.modelOrSubtype;
                component.recognizedSubcircuitFile = it->second;
            }
        }

        components.push_back(component);
    }

    return true;
}

} // namespace

std::string toString(ComponentKind kind) {
    switch (kind) {
    case ComponentKind::Source: return "source";
    case ComponentKind::Passive: return "passive";
    case ComponentKind::Semiconductor: return "semiconductor";
    case ComponentKind::Subcircuit: return "subcircuit";
    case ComponentKind::Unknown:
    default:
        return "unknown";
    }
}

bool traceComponentsInNetlist(
    const std::string& netlistPath,
    std::vector<Component>& components,
    std::string& errorMessage
) {
    components.clear();

    std::set<std::string> visitedFiles;
    std::unordered_map<std::string, std::string> subcktDefinitions;
    if (!parseOneFile(netlistPath, visitedFiles, subcktDefinitions, components, errorMessage)) {
        return false;
    }

    // Second pass resolution for subcircuit instances discovered before definition.
    for (auto& component : components) {
        if (component.kind != ComponentKind::Subcircuit || component.modelOrSubtype.empty()) {
            continue;
        }
        const auto it = subcktDefinitions.find(Utils::toLower(component.modelOrSubtype));
        if (it != subcktDefinitions.end()) {
            component.recognizedSubcircuit = true;
            component.recognizedSubcircuitName = component.modelOrSubtype;
            component.recognizedSubcircuitFile = it->second;
        }
    }

    return true;
}

} // namespace XyceSolver
