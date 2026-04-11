#include "SimulationManager.h"

#include "CircuitTemplate.h"
#include "Component.h"
#include "TextPathUtils.h"
#include "XyceSimulator.h"

#include <chrono>
#include <fstream>
#include <iostream>
#include <limits.h>
#include <sstream>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

namespace XyceSolver {

namespace {

bool ensureDirectoryExists(const std::string& directory, std::string& errorMessage) {
    if (directory.empty()) {
        errorMessage = "Output directory is empty";
        return false;
    }

    std::size_t pos = 0;
    while (pos < directory.size() && directory[pos] == '/') {
        ++pos;
    }

    std::string current = directory.empty() ? std::string() : (directory[0] == '/' ? "/" : "");
    while (pos <= directory.size()) {
        const std::size_t next = directory.find('/', pos);
        const std::string part = directory.substr(pos, next == std::string::npos ? std::string::npos : next - pos);
        if (!part.empty()) {
            if (!current.empty() && current.back() != '/') {
                current += '/';
            }
            current += part;

            struct stat st {};
            if (stat(current.c_str(), &st) != 0) {
                if (mkdir(current.c_str(), 0755) != 0) {
                    errorMessage = "Failed to create directory: " + current;
                    return false;
                }
            } else if (!S_ISDIR(st.st_mode)) {
                errorMessage = "Path exists and is not a directory: " + current;
                return false;
            }
        }

        if (next == std::string::npos) {
            break;
        }
        pos = next + 1;
    }

    return true;
}

std::string nowSuffix() {
    const auto now = std::chrono::system_clock::now();
    const auto ticks = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
    return std::to_string(ticks);
}

std::string buildRunId(const std::string& outputPrefix) {
    return outputPrefix + "_" + nowSuffix();
}

std::string composeOutputPrefix(const std::string& basePrefix, const std::string& simulationLengthTag) {
    const std::string prefix = basePrefix.empty() ? "run" : basePrefix;
    if (simulationLengthTag.empty()) {
        return prefix;
    }
    return prefix + "_len-" + simulationLengthTag;
}

bool writeTextFile(const std::string& filePath, const std::string& text, std::string& errorMessage) {
    std::ofstream out(filePath);
    if (!out.is_open()) {
        errorMessage = "Failed to write file: " + filePath;
        return false;
    }
    out << text;
    return true;
}

std::string joinTokens(const std::vector<std::string>& tokens) {
    std::ostringstream out;
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        if (i > 0) {
            out << ' ';
        }
        out << tokens[i];
    }
    return out.str();
}

bool fileExists(const std::string& path) {
    struct stat st {};
    return stat(path.c_str(), &st) == 0;
}

bool isAbsolutePath(const std::string& path) {
    return !path.empty() && path[0] == '/';
}

std::string makeAbsolutePath(const std::string& path) {
    if (path.empty() || isAbsolutePath(path)) {
        return path;
    }

    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof(cwd)) == nullptr) {
        return path;
    }
    return Utils::joinPath(std::string(cwd), path);
}

bool rewriteNetlistForRuntime(
    const std::string& inputNetlistPath,
    const std::string& outputNetlistPath,
    const std::string& includeBaseDirectory,
    const std::string& simulationLengthTag,
    bool& simulationLengthApplied,
    bool& includeNormalizationApplied,
    std::string& errorMessage
) {
    simulationLengthApplied = false;
    includeNormalizationApplied = false;

    std::ifstream in(inputNetlistPath);
    if (!in.is_open()) {
        errorMessage = "Failed to open runtime netlist input: " + inputNetlistPath;
        return false;
    }

    std::ofstream out(outputNetlistPath);
    if (!out.is_open()) {
        errorMessage = "Failed to create runtime netlist output: " + outputNetlistPath;
        return false;
    }

    std::string line;
    while (std::getline(in, line)) {
        const std::string trimmed = Utils::trim(line);
        if (!trimmed.empty() && trimmed[0] != '*' && trimmed[0] != ';') {
            std::vector<std::string> tokens = Utils::splitWhitespace(trimmed);
            if (!tokens.empty()) {
                const std::string directive = Utils::toLower(tokens[0]);
                if (directive == ".include" && tokens.size() >= 2) {
                    const std::string includeToken = Utils::stripDoubleQuotes(tokens[1]);
                    const std::string resolvedPath = isAbsolutePath(includeToken)
                        ? includeToken
                        : Utils::joinPath(includeBaseDirectory, includeToken);

                    if (!fileExists(resolvedPath)) {
                        errorMessage = "Included file not found: " + resolvedPath +
                            " (from .include " + includeToken + ")";
                        return false;
                    }

                    if (!isAbsolutePath(includeToken)) {
                        includeNormalizationApplied = true;
                    }

                    tokens[1] = "\"" + resolvedPath + "\"";
                    out << joinTokens(tokens) << "\n";
                    continue;
                }

                if (directive == ".tran" && !simulationLengthTag.empty()) {
                    if (tokens.size() < 3) {
                        errorMessage = "Invalid .tran line while applying --sim-length in: " + inputNetlistPath;
                        return false;
                    }
                    tokens[2] = simulationLengthTag;
                    out << joinTokens(tokens) << "\n";
                    simulationLengthApplied = true;
                    continue;
                }
            }
        }

        out << line << "\n";
    }

    return true;
}

void appendMetadata(
    std::ofstream& out,
    const std::string& key,
    const std::string& value
) {
    out << key << ": " << value << "\n";
}

void writeComponentMetadata(std::ofstream& out, const std::vector<Component>& components) {
    appendMetadata(out, "component_count", std::to_string(components.size()));

    for (std::size_t i = 0; i < components.size(); ++i) {
        const Component& component = components[i];
        const std::string prefix = "component." + std::to_string(i) + ".";

        appendMetadata(out, prefix + "name", component.instanceName);
        appendMetadata(out, prefix + "kind", toString(component.kind));
        appendMetadata(out, prefix + "model", component.modelOrSubtype);
        appendMetadata(out, prefix + "source_file", component.sourceFile);
        appendMetadata(out, prefix + "line", std::to_string(component.lineNumber));
        appendMetadata(out, prefix + "subckt_recognized", component.recognizedSubcircuit ? "true" : "false");

        if (component.recognizedSubcircuit) {
            appendMetadata(out, prefix + "subckt_name", component.recognizedSubcircuitName);
            appendMetadata(out, prefix + "subckt_file", component.recognizedSubcircuitFile);
        }

        if (!component.nodes.empty()) {
            std::string nodes;
            for (std::size_t n = 0; n < component.nodes.size(); ++n) {
                if (n > 0) {
                    nodes += ",";
                }
                nodes += component.nodes[n];
            }
            appendMetadata(out, prefix + "nodes", nodes);
        }

        for (const auto& kv : component.characteristics) {
            appendMetadata(out, prefix + "characteristic." + kv.first, kv.second);
        }
    }
}

} // namespace

int BatchRunSummary::successCount() const {
    int count = 0;
    for (const auto& run : runs) {
        if (run.success) {
            ++count;
        }
    }
    return count;
}

int BatchRunSummary::failureCount() const {
    return static_cast<int>(runs.size()) - successCount();
}

SimulationManager::SimulationManager(bool verbose) : verbose_(verbose) {}

bool SimulationManager::inspectComponents(
    const std::string& netlistPath,
    std::vector<Component>& components,
    std::string& errorMessage
) const {
    return traceComponentsInNetlist(netlistPath, components, errorMessage);
}

SimulationRunResult SimulationManager::runSingle(
    const std::string& netlistPath,
    const std::string& outputDirectory,
    const std::string& outputPrefix,
    const std::string& simulationLengthTag,
    const std::map<std::string, std::string>& parameters,
    const std::vector<std::string>& pluginLibraries,
    AnalysisType analysisType
) const {
    SimulationRunResult run;
    run.analysisType = analysisType;

    const std::string resolvedOutputDirectory = makeAbsolutePath(outputDirectory);

    std::string errorMessage;
    if (!ensureDirectoryExists(resolvedOutputDirectory, errorMessage)) {
        run.errorMessage = errorMessage;
        return run;
    }

    const std::string effectivePrefix = composeOutputPrefix(outputPrefix, simulationLengthTag);
    run.runId = buildRunId(effectivePrefix);
    run.netlistPath = netlistPath;
    run.outputPrnFile = Utils::joinPath(resolvedOutputDirectory, run.runId + ".prn");
    run.outputCsvFile = Utils::joinPath(resolvedOutputDirectory, run.runId + ".csv");
    run.metadataFile = Utils::joinPath(resolvedOutputDirectory, run.runId + ".meta.txt");
    const std::string sourceNetlistDirectory = Utils::directoryName(netlistPath);

    std::string netlistToRun = netlistPath;

    std::vector<std::string> resolvedPluginLibraries;
    resolvedPluginLibraries.reserve(pluginLibraries.size());
    for (const auto& pluginLibrary : pluginLibraries) {
        const std::string resolvedPath = makeAbsolutePath(pluginLibrary);
        if (!fileExists(resolvedPath)) {
            run.errorMessage = "Plugin library not found: " + resolvedPath;
            return run;
        }
        resolvedPluginLibraries.push_back(resolvedPath);
    }

    if (!parameters.empty()) {
        CircuitTemplate circuitTemplate;
        if (!circuitTemplate.loadFromFile(netlistPath, errorMessage)) {
            run.errorMessage = errorMessage;
            return run;
        }

        const std::string instantiated = circuitTemplate.instantiate(parameters, errorMessage);
        if (instantiated.empty()) {
            run.errorMessage = errorMessage;
            return run;
        }

        netlistToRun = Utils::joinPath(resolvedOutputDirectory, run.runId + ".cir");
        if (!writeTextFile(netlistToRun, instantiated, errorMessage)) {
            run.errorMessage = errorMessage;
            return run;
        }
        run.netlistPath = netlistToRun;
    }

    bool simulationLengthApplied = false;
    bool includeNormalizationApplied = false;
    if (!parameters.empty() || !simulationLengthTag.empty()) {
        const std::string runtimeNetlistPath = Utils::joinPath(resolvedOutputDirectory, run.runId + "_runtime.cir");
        if (!rewriteNetlistForRuntime(
                netlistToRun,
                runtimeNetlistPath,
                sourceNetlistDirectory,
                simulationLengthTag,
                simulationLengthApplied,
                includeNormalizationApplied,
                errorMessage
            )) {
            run.errorMessage = errorMessage;
            return run;
        }
        netlistToRun = runtimeNetlistPath;
        run.netlistPath = netlistToRun;

        if (!simulationLengthTag.empty() && !simulationLengthApplied) {
            run.errorMessage = "--sim-length provided but no valid .tran statement was found in netlist";
            return run;
        }
    }

    std::string traceError;
    if (!traceComponentsInNetlist(netlistToRun, run.components, traceError) && verbose_) {
        std::cerr << "[SimulationManager] Component tracing skipped: " << traceError << "\n";
    }

#ifdef XYCE_AVAILABLE
    XyceSimulator simulator(verbose_);
    if (!simulator.loadNetlistFromFile(netlistToRun)) {
        run.errorMessage = simulator.getLastError();
        return run;
    }
    simulator.setPluginLibraries(resolvedPluginLibraries);

    auto result = simulator.run_output(run.outputPrnFile);
    if (!result.success) {
        run.errorMessage = result.error_message;
        return run;
    }

    if (!simulator.exportToCSV(run.outputPrnFile, run.outputCsvFile)) {
        run.errorMessage = "Simulation completed, but CSV export failed";
        return run;
    }

    run.success = true;
#else
    (void)analysisType;
    run.errorMessage = "Xyce support not available in current build";
#endif

    std::ofstream meta(run.metadataFile);
    if (meta.is_open()) {
        appendMetadata(meta, "run_id", run.runId);
        appendMetadata(meta, "analysis", toString(analysisType));
        appendMetadata(meta, "simulation_length_tag", simulationLengthTag);
        appendMetadata(meta, "simulation_length_applied", simulationLengthApplied ? "true" : "false");
        appendMetadata(meta, "include_normalization_applied", includeNormalizationApplied ? "true" : "false");
        appendMetadata(meta, "source_netlist", netlistPath);
        appendMetadata(meta, "used_netlist", run.netlistPath);
        appendMetadata(meta, "prn_output", run.outputPrnFile);
        appendMetadata(meta, "csv_output", run.outputCsvFile);
        appendMetadata(meta, "plugin_count", std::to_string(resolvedPluginLibraries.size()));
        for (std::size_t i = 0; i < resolvedPluginLibraries.size(); ++i) {
            appendMetadata(meta, "plugin." + std::to_string(i), resolvedPluginLibraries[i]);
        }
        writeComponentMetadata(meta, run.components);
        for (const auto& kv : parameters) {
            appendMetadata(meta, "param." + kv.first, kv.second);
        }
    }

    return run;
}

bool SimulationManager::runBatchFromFile(
    const std::string& configPath,
    BatchRunSummary& summary,
    std::string& errorMessage
) const {
    BatchConfig config;
    if (!loadBatchConfigFromJson(configPath, config, errorMessage)) {
        return false;
    }

    summary.runs.clear();

    for (const auto& job : config.jobs) {
        const auto expandedJobs = expandSweepJobs(job);
        for (const auto& expanded : expandedJobs) {
            const SimulationRunResult run = runSingle(
                expanded.netlistPath,
                config.outputDirectory,
                expanded.outputPrefix,
                "",
                expanded.parameters,
                expanded.pluginLibraries,
                expanded.analysisType
            );
            summary.runs.push_back(run);

            if (verbose_) {
                if (run.success) {
                    std::cout << "[SimulationManager] Run succeeded: " << run.runId << "\n";
                } else {
                    std::cerr << "[SimulationManager] Run failed: " << run.runId
                              << " error=" << run.errorMessage << "\n";
                }
            }
        }
    }

    return true;
}

} // namespace XyceSolver
