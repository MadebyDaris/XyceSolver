#ifndef XYCESOLVER_SIMULATION_MANAGER_H
#define XYCESOLVER_SIMULATION_MANAGER_H

#include "Component.h"
#include "SimulationConfig.h"

#include <string>
#include <vector>

namespace XyceSolver {

struct SimulationRunResult {
    std::string runId;
    std::string netlistPath;
    std::string outputPrnFile;
    std::string outputCsvFile;
    std::string metadataFile;
    AnalysisType analysisType = AnalysisType::Auto;
    std::vector<Component> components;
    bool success = false;
    std::string errorMessage;
};

struct BatchRunSummary {
    std::vector<SimulationRunResult> runs;

    int successCount() const;
    int failureCount() const;
};

class SimulationManager {
public:
    explicit SimulationManager(bool verbose = false);

    bool inspectComponents(
        const std::string& netlistPath,
        std::vector<Component>& components,
        std::string& errorMessage
    ) const;

    SimulationRunResult runSingle(
        const std::string& netlistPath,
        const std::string& outputDirectory,
        const std::string& outputPrefix,
        const std::string& simulationLengthTag,
        const std::map<std::string, std::string>& parameters,
        const std::vector<std::string>& pluginLibraries,
        AnalysisType analysisType
    ) const;

    bool runBatchFromFile(
        const std::string& configPath,
        BatchRunSummary& summary,
        std::string& errorMessage
    ) const;

private:
    bool verbose_;
};

} // namespace XyceSolver

#endif // XYCESOLVER_SIMULATION_MANAGER_H
