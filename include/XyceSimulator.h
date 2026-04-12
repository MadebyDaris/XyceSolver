/**
 * @file XyceSimulator.h
 * @brief Wrapper class for Xyce circuit simulation API
 * 
 * Provides a simplified interface to Xyce's C++ API for running
 * circuit simulations programmatically.
 */

#ifndef XYCESOLVER_XYCE_SIMULATOR_H
#define XYCESOLVER_XYCE_SIMULATOR_H

#ifdef XYCE_AVAILABLE

// We will encapsulate the Xyce includes entirely within the cpp file
// to prevent massive Trilinos/Xyce header pollution downstream
#include <string>
#include <vector>
#include <memory>
#include <functional>

namespace XyceSolver {

/**
 * @brief Result data from simulation
 */
struct SimulationResult {
    std::vector<double> time_points;
    std::vector<std::string> node_names;
    std::vector<std::vector<double>> node_voltages;
    bool success;
    std::string error_message;
};

/**
 * @brief Callback function type for time-step callbacks
 * 
 * Called at each time step with: time, node_names, node_voltages
 */
using TimeStepCallback = std::function<void(
    double time,
    const std::vector<std::string>& node_names,
    const std::vector<double>& node_voltages
)>;

/**
 * @brief Wrapper for Xyce simulation
 * 
 * allows
 * - Load netlists from files or strings
 * - Run simulations
 * - Retrieve results
 * - Set callbacks for real-time data access
 */
class XyceSimulator {
public:

    explicit XyceSimulator(bool verbose = false);
    
    ~XyceSimulator();
    
    XyceSimulator(const XyceSimulator&) = delete;
    XyceSimulator& operator=(const XyceSimulator&) = delete;
    
    XyceSimulator(XyceSimulator&&) noexcept;
    XyceSimulator& operator=(XyceSimulator&&) noexcept;
    
    /**
     * @brief Load a netlist from file
     */
    bool loadNetlistFromFile(const std::string& filepath);
    
    /** * @brief Load a netlist from a string */
    bool loadNetlistFromString(const std::string& netlist_content);
    
    /**
     * @brief Set simulation option
     * @param option Option name (e.g., "TEMP", "RELTOL")
     * @param value Option value
     */
    void setOption(const std::string& option, const std::string& value);
    
    /**
     * @brief Set a callback for time-step events
     * 
     * The callback is invoked at each simulation time step,
     * allowing real-time access to simulation data.
     * 
     * @param callback Function to call at each time step
     */
    void setTimeStepCallback(TimeStepCallback callback);
    
    /**
     * @brief Run the simulation
     * @return SimulationResult containing output data
     */
    SimulationResult run();


    /**
     * @brief Run the simulation and return output in a file
     * @return SimulationResult containing output data
     */
    SimulationResult run_output(std::string output_file = "xyce_output.prn");

    /**
     * @brief Set global suffix for the output .prn file
     */
    void setOutputFileSuffix(const std::string& suffix);

    /**
     * @brief Set parameters to be substituted dynamically in the netlist
     */
    void setNetlistParameters(const std::vector<std::pair<std::string, std::string>>& params);

    /**
     * @brief Set Xyce plugin libraries to load at runtime
     */
    void setPluginLibraries(const std::vector<std::string>& pluginLibraries);

    /**
     * @brief Register a reusable subcircuit definition block
     */
    void registerSubcircuit(const std::string& name, const std::string& definition);

    /**
     * @brief Add a raw snippet (e.g. .model/.param lines) to prepend for string netlists
     */
    void addCustomSnippet(const std::string& snippet);

    /**
     * @brief Add an include file directive to prepend for string netlists
     */
    void addCustomIncludeFile(const std::string& filepath);

    /**
     * @brief Clear all registered custom includes/snippets/subcircuits
     */
    void clearCustomComponents();

    /**
     * @brief Render current custom prelude content
     */
    std::string getCustomPrelude() const;

    /**
     * @brief Parse Xyce's .prn output file and convert to CSV
     * @param prn_file Path to the .prn file (default: auto-detected based on netlist name)
     * @param csv_file Path to output CSV file
     * @return true if conversion successful
     */
    bool exportToCSV(const std::string& prn_file = "", const std::string& csv_file = "output.csv") const;

    /**
     * @brief Get the auto-generated .prn file path
     */
    std::string getPrnFilePath() const;
    
    /**
     * @brief Check if netlist is loaded
     */
    bool isReady() const;
    
    /**
     * @brief Get last error message
     */
    std::string getLastError() const;

private:
    class Impl;
    std::unique_ptr<Impl> pimpl_;
    std::string last_error_;
};

} // namespace XyceSolver

#else // XYCE_NOT_AVAILABLE

#include <string>
#include <utility>
#include <stdexcept>
#include <vector>

namespace XyceSolver {

/**
 * @brief Stub implementation when Xyce is not available
 */
class XyceSimulator {
public:
    explicit XyceSimulator(bool = false) {
        throw std::runtime_error(
            "XyceSimulator: Xyce library not available. "
            "Build Xyce with scripts/build_xyce.sh and reconfigure with -DXYCE_ROOT=<path>"
        );
    }
    
    bool loadNetlistFromFile(const std::string&) { return false; }
    bool loadNetlistFromString(const std::string&) { return false; }
    void setOption(const std::string&, const std::string&) {}
    void setOutputFileSuffix(const std::string&) {}
    void setNetlistParameters(const std::vector<std::pair<std::string, std::string>>&) {}
    void setPluginLibraries(const std::vector<std::string>&) {}
    void registerSubcircuit(const std::string&, const std::string&) {}
    void addCustomSnippet(const std::string&) {}
    void addCustomIncludeFile(const std::string&) {}
    void clearCustomComponents() {}
    std::string getCustomPrelude() const { return ""; }
    bool exportToCSV(const std::string&, const std::string&) { return false; }
    std::string getPrnFilePath() const { return ""; }

    struct SimulationResult {
        bool success = false;
        std::string error_message = "Xyce not available";
    };

    SimulationResult run() { return SimulationResult{}; }
    bool isReady() const { return false; }
    std::string getLastError() const { return "Xyce library not linked"; }
};

}

#endif // XYCE_AVAILABLE

#endif // XYCESOLVER_XYCE_SIMULATOR_H
