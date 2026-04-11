#ifndef XYCESOLVER_SIMULATION_CONFIG_H
#define XYCESOLVER_SIMULATION_CONFIG_H

#include <map>
#include <string>
#include <vector>

namespace XyceSolver {

enum class AnalysisType {
    Auto,
    Transient,
    AC,
    DC
};

struct SweepDefinition {
    std::string parameterName;
    std::vector<std::string> values;
};

struct SimulationJobConfig {
    std::string name;
    std::string netlistPath;
    std::string outputPrefix;
    AnalysisType analysisType = AnalysisType::Auto;
    std::map<std::string, std::string> parameters;
    std::vector<std::string> pluginLibraries;
    bool hasSweep = false;
    SweepDefinition sweep;
};

struct BatchConfig {
    std::string outputDirectory = "batch_results";
    std::vector<std::string> pluginLibraries;
    std::vector<SimulationJobConfig> jobs;
};

std::string toString(AnalysisType analysisType);
AnalysisType parseAnalysisType(const std::string& value);

bool loadBatchConfigFromJson(
    const std::string& configPath,
    BatchConfig& batchConfig,
    std::string& errorMessage
);

std::vector<SimulationJobConfig> expandSweepJobs(const SimulationJobConfig& job);

} // namespace XyceSolver

#endif // XYCESOLVER_SIMULATION_CONFIG_H
