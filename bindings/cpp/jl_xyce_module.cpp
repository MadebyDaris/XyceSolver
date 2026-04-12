#include "JlXyceWrapper.h"

#include "jlcxx/jlcxx.hpp"
#include "jlcxx/stl.hpp"

JLCXX_MODULE define_julia_module(jlcxx::Module& mod) {
    using namespace XyceSolver;

    mod.add_type<JlSimulationResult>("SimulationResult")
        .constructor<>()
        .method("success", [](const JlSimulationResult& r) { return r.success; })
        .method("error_message", [](const JlSimulationResult& r) { return r.errorMessage; })
        .method("prn_file_path", [](const JlSimulationResult& r) { return r.prnFilePath; });

    mod.add_type<JlSimulationData>("SimulationData")
        .constructor<>()
        .method("success", [](const JlSimulationData& r) { return r.success; })
        .method("error_message", [](const JlSimulationData& r) { return r.errorMessage; })
        .method("prn_file_path", [](const JlSimulationData& r) { return r.prnFilePath; })
        .method("parameter_pairs", [](const JlSimulationData& r) { return r.parameterPairs; })
        .method("plugin_libraries", [](const JlSimulationData& r) { return r.pluginLibraries; })
        .method("time_points", [](const JlSimulationData& r) { return r.timePoints; })
        .method("node_names", [](const JlSimulationData& r) { return r.nodeNames; })
        .method("node_voltages", [](const JlSimulationData& r) { return r.nodeVoltages; });

    mod.add_type<JlXyceWrapper>("XyceSimulator")
        .constructor<bool>()
        .method("loadNetlistFile", &JlXyceWrapper::loadNetlistFile)
        .method("loadNetlistString", &JlXyceWrapper::loadNetlistString)
        .method("setOutputFileSuffix", &JlXyceWrapper::setOutputFileSuffix)
        .method("setParameter", &JlXyceWrapper::setParameter)
        .method("clearParameters", &JlXyceWrapper::clearParameters)
        .method("addPluginLibrary", &JlXyceWrapper::addPluginLibrary)
        .method("clearPluginLibraries", &JlXyceWrapper::clearPluginLibraries)
        .method("registerSubcircuitDefinition", &JlXyceWrapper::registerSubcircuitDefinition)
        .method("appendIncludeFile", &JlXyceWrapper::appendIncludeFile)
        .method("appendInlineSnippet", &JlXyceWrapper::appendInlineSnippet)
        .method("clearCustomDefinitions", &JlXyceWrapper::clearCustomDefinitions)
        .method("getCustomDefinitionsPrelude", &JlXyceWrapper::getCustomDefinitionsPrelude)
        .method("runSimulation", &JlXyceWrapper::run)
        .method("runSimulationOutput", &JlXyceWrapper::runOutput)
        .method("runSimulationData", &JlXyceWrapper::runData)
        .method("runSimulationDataOutput", &JlXyceWrapper::runDataOutput)
        .method("exportToCSV", &JlXyceWrapper::exportToCSV)
        .method("getPrnFilePath", &JlXyceWrapper::getPrnFilePath)
        .method("isReady", &JlXyceWrapper::isReady)
        .method("getLastError", &JlXyceWrapper::getLastError)
        .method("debugState", &JlXyceWrapper::debugState);
}
