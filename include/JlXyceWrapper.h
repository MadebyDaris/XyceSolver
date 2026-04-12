#ifndef XYCESOLVER_JL_XYCE_WRAPPER_H
#define XYCESOLVER_JL_XYCE_WRAPPER_H

#include "XyceSimulator.h"

#include <string>
#include <utility>
#include <vector>

namespace XyceSolver {

struct JlSimulationResult {
    bool success = false;
    std::string errorMessage;
    std::string prnFilePath;
};

struct JlSimulationData {
    bool success = false;
    std::string errorMessage;
    std::string prnFilePath;
    std::vector<std::string> parameterPairs;
    std::vector<std::string> pluginLibraries;
    std::vector<double> timePoints;
    std::vector<std::string> nodeNames;
    std::vector<std::vector<double>> nodeVoltages;
};

class JlXyceWrapper {
public:
    explicit JlXyceWrapper(bool verbose = false);

    bool loadNetlistFile(const std::string& filepath);
    bool loadNetlistString(const std::string& netlistContent);

    void setOutputFileSuffix(const std::string& suffix);

    void setParameter(const std::string& key, const std::string& value);
    void clearParameters();

    void addPluginLibrary(const std::string& libraryPath);
    void clearPluginLibraries();

    void registerSubcircuitDefinition(const std::string& name, const std::string& definition);
    void appendIncludeFile(const std::string& filepath);
    void appendInlineSnippet(const std::string& snippet);
    void clearCustomDefinitions();
    std::string getCustomDefinitionsPrelude() const;

    JlSimulationResult run();
    JlSimulationResult runOutput(const std::string& outputFile);
    JlSimulationData runData();
    JlSimulationData runDataOutput(const std::string& outputFile);

    bool exportToCSV(const std::string& prnFile, const std::string& csvFile) const;

    std::string getPrnFilePath() const;
    bool isReady() const;
    std::string getLastError() const;
    std::string debugState() const;

private:
    void applyConfiguration();

    XyceSimulator simulator_;
    std::vector<std::pair<std::string, std::string>> parameters_;
    std::vector<std::string> pluginLibraries_;
};

} // namespace XyceSolver

#endif // XYCESOLVER_JL_XYCE_WRAPPER_H
