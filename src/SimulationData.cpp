/**
 * @file SimulationData.cpp
 * @brief In-memory simulation execution helpers
 */

#include "SimulationData.h"

namespace XyceSolver {

namespace {

SimulationData buildBaseData(
    const std::string& sourceType,
    const std::string& sourceReference,
    const std::map<std::string, std::string>& parameters,
    const std::vector<std::string>& pluginLibraries,
    const std::string& outputSuffix
) {
    SimulationData data;
    data.sourceType = sourceType;
    data.sourceReference = sourceReference;
    data.parameters = parameters;
    data.pluginLibraries = pluginLibraries;
    data.outputSuffix = outputSuffix;
    return data;
}

SimulationData runConfiguredSimulation(
    XyceSimulator& simulator,
    const SimulationData& seed
) {
    SimulationData data = seed;

    if (!data.outputSuffix.empty()) {
        simulator.setOutputFileSuffix(data.outputSuffix);
    }
    if (!data.parameters.empty()) {
        std::vector<std::pair<std::string, std::string>> params;
        params.reserve(data.parameters.size());
        for (const auto& kv : data.parameters) {
            params.push_back(kv);
        }
        simulator.setNetlistParameters(params);
    }
    if (!data.pluginLibraries.empty()) {
        simulator.setPluginLibraries(data.pluginLibraries);
    }

    data.result = simulator.run();
    data.success = data.result.success;
    data.errorMessage = data.result.error_message;
    data.prnFilePath = simulator.getPrnFilePath();
    return data;
}

} // namespace

SimulationData runSimulationDataFromFile(
    const std::string& netlistPath,
    const std::map<std::string, std::string>& parameters,
    const std::vector<std::string>& pluginLibraries,
    const std::string& outputSuffix,
    bool verbose
) {
    SimulationData data = buildBaseData("file", netlistPath, parameters, pluginLibraries, outputSuffix);

    XyceSimulator simulator(verbose);
    if (!simulator.loadNetlistFromFile(netlistPath)) {
        data.success = false;
        data.errorMessage = simulator.getLastError();
        return data;
    }

    return runConfiguredSimulation(simulator, data);
}

SimulationData runSimulationDataFromString(
    const std::string& netlistContent,
    const std::map<std::string, std::string>& parameters,
    const std::vector<std::string>& pluginLibraries,
    const std::string& outputSuffix,
    bool verbose
) {
    SimulationData data = buildBaseData("string", "inline", parameters, pluginLibraries, outputSuffix);

    XyceSimulator simulator(verbose);
    if (!simulator.loadNetlistFromString(netlistContent)) {
        data.success = false;
        data.errorMessage = simulator.getLastError();
        return data;
    }

    return runConfiguredSimulation(simulator, data);
}

} // namespace XyceSolver