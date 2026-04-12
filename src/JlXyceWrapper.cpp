#include "JlXyceWrapper.h"

#include <sstream>

namespace XyceSolver {

namespace {

std::vector<std::string> collectParameterPairs(const std::vector<std::pair<std::string, std::string>>& params) {
    std::vector<std::string> pairs;
    pairs.reserve(params.size());
    for (const auto& kv : params) {
        pairs.push_back(kv.first + "=" + kv.second);
    }
    return pairs;
}

JlSimulationData toJlSimulationData(
    const SimulationResult& result,
    const std::string& prnFilePath,
    const std::vector<std::pair<std::string, std::string>>& params,
    const std::vector<std::string>& plugins
) {
    JlSimulationData out;
    out.success = result.success;
    out.errorMessage = result.error_message;
    out.prnFilePath = prnFilePath;
    out.parameterPairs = collectParameterPairs(params);
    out.pluginLibraries = plugins;
    out.timePoints = result.time_points;
    out.nodeNames = result.node_names;
    out.nodeVoltages = result.node_voltages;
    return out;
}

} // namespace

JlXyceWrapper::JlXyceWrapper(bool verbose)
    : simulator_(verbose) {}

bool JlXyceWrapper::loadNetlistFile(const std::string& filepath) {
    return simulator_.loadNetlistFromFile(filepath);
}

bool JlXyceWrapper::loadNetlistString(const std::string& netlistContent) {
    return simulator_.loadNetlistFromString(netlistContent);
}

void JlXyceWrapper::setOutputFileSuffix(const std::string& suffix) {
    simulator_.setOutputFileSuffix(suffix);
}

void JlXyceWrapper::setParameter(const std::string& key, const std::string& value) {
    for (auto& kv : parameters_) {
        if (kv.first == key) {
            kv.second = value;
            return;
        }
    }
    parameters_.push_back(std::make_pair(key, value));
}

void JlXyceWrapper::clearParameters() {
    parameters_.clear();
}

void JlXyceWrapper::addPluginLibrary(const std::string& libraryPath) {
    if (!libraryPath.empty()) {
        pluginLibraries_.push_back(libraryPath);
    }
}

void JlXyceWrapper::clearPluginLibraries() {
    pluginLibraries_.clear();
}

void JlXyceWrapper::registerSubcircuitDefinition(const std::string& name, const std::string& definition) {
    simulator_.registerSubcircuit(name, definition);
}

void JlXyceWrapper::appendIncludeFile(const std::string& filepath) {
    simulator_.addCustomIncludeFile(filepath);
}

void JlXyceWrapper::appendInlineSnippet(const std::string& snippet) {
    simulator_.addCustomSnippet(snippet);
}

void JlXyceWrapper::clearCustomDefinitions() {
    simulator_.clearCustomComponents();
}

std::string JlXyceWrapper::getCustomDefinitionsPrelude() const {
    return simulator_.getCustomPrelude();
}

void JlXyceWrapper::applyConfiguration() {
    simulator_.setNetlistParameters(parameters_);
    simulator_.setPluginLibraries(pluginLibraries_);
}

JlSimulationResult JlXyceWrapper::run() {
    applyConfiguration();

    const SimulationResult result = simulator_.run();
    JlSimulationResult out;
    out.success = result.success;
    out.errorMessage = result.error_message;
    out.prnFilePath = simulator_.getPrnFilePath();
    return out;
}

JlSimulationResult JlXyceWrapper::runOutput(const std::string& outputFile) {
    applyConfiguration();

    const SimulationResult result = simulator_.run_output(outputFile);
    JlSimulationResult out;
    out.success = result.success;
    out.errorMessage = result.error_message;
    out.prnFilePath = simulator_.getPrnFilePath();
    return out;
}

JlSimulationData JlXyceWrapper::runData() {
    applyConfiguration();

    const SimulationResult result = simulator_.run();
    return toJlSimulationData(
        result,
        simulator_.getPrnFilePath(),
        parameters_,
        pluginLibraries_
    );
}

JlSimulationData JlXyceWrapper::runDataOutput(const std::string& outputFile) {
    applyConfiguration();

    const SimulationResult result = simulator_.run_output(outputFile);
    return toJlSimulationData(
        result,
        simulator_.getPrnFilePath(),
        parameters_,
        pluginLibraries_
    );
}

bool JlXyceWrapper::exportToCSV(const std::string& prnFile, const std::string& csvFile) const {
    return simulator_.exportToCSV(prnFile, csvFile);
}

std::string JlXyceWrapper::getPrnFilePath() const {
    return simulator_.getPrnFilePath();
}

bool JlXyceWrapper::isReady() const {
    return simulator_.isReady();
}

std::string JlXyceWrapper::getLastError() const {
    return simulator_.getLastError();
}

std::string JlXyceWrapper::debugState() const {
    std::ostringstream out;
    out << "isReady=" << (simulator_.isReady() ? "true" : "false") << "\n";
    out << "lastError=" << simulator_.getLastError() << "\n";
    out << "prnFilePath=" << simulator_.getPrnFilePath() << "\n";
    out << "parameterCount=" << parameters_.size() << "\n";
    for (std::size_t i = 0; i < parameters_.size(); ++i) {
        out << "param[" << i << "]=" << parameters_[i].first << "=" << parameters_[i].second << "\n";
    }
    out << "pluginCount=" << pluginLibraries_.size() << "\n";
    for (std::size_t i = 0; i < pluginLibraries_.size(); ++i) {
        out << "plugin[" << i << "]=" << pluginLibraries_[i] << "\n";
    }
    return out.str();
}

} // namespace XyceSolver
