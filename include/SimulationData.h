#ifndef XYCESOLVER_SIMULATION_DATA_H
#define XYCESOLVER_SIMULATION_DATA_H

#include "XyceSimulator.h"

#include <map>
#include <string>
#include <vector>

namespace XyceSolver {

struct SimulationData {
    std::string sourceType;
    std::string sourceReference;
    std::map<std::string, std::string> parameters;
    std::vector<std::string> pluginLibraries;
    std::string outputSuffix;

    bool success = false;
    std::string errorMessage;
    std::string prnFilePath;
    SimulationResult result;
};

SimulationData runSimulationDataFromFile(
    const std::string& netlistPath,
    const std::map<std::string, std::string>& parameters = {},
    const std::vector<std::string>& pluginLibraries = {},
    const std::string& outputSuffix = "",
    bool verbose = false
);

SimulationData runSimulationDataFromString(
    const std::string& netlistContent,
    const std::map<std::string, std::string>& parameters = {},
    const std::vector<std::string>& pluginLibraries = {},
    const std::string& outputSuffix = "",
    bool verbose = false
);

} // namespace XyceSolver

#endif // XYCESOLVER_SIMULATION_DATA_H
