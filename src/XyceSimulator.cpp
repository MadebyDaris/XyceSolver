/**
 * @file XyceSimulator.cpp
 * @brief Implementation of Xyce wrapper class
 * Xyce's C++ API wrapper to provide a modern C++ interface
 */
#include "XyceSimulator.h"
#include "TextPathUtils.h"

#ifdef XYCE_AVAILABLE

#include <iostream>
#include <fstream>
#include <sstream>
#include <cstring>
#include <limits.h>
#include <stdlib.h>
#include <unistd.h>
#include <vector>

#include <N_CIR_Xyce.h>

namespace XyceSolver {

namespace {

std::vector<std::string> buildXyceArgs(
    const std::string& netlistFile,
    const std::string& outputFile,
    const std::vector<std::string>& pluginLibraries
) {
    std::vector<std::string> args;
    args.push_back("Xyce");
    for (const auto& plugin : pluginLibraries) {
        if (!plugin.empty()) {
            args.push_back("-plugin");
            args.push_back(plugin);
        }
    }
    if (!outputFile.empty()) {
        args.push_back("-o");
        args.push_back(outputFile);
    }
    args.push_back(netlistFile);
    return args;
}

Xyce::Circuit::Simulator::RunStatus initializeWithArgs(
    Xyce::Circuit::Simulator& xyce,
    const std::vector<std::string>& args
) {
    std::vector<char*> argv;
    argv.reserve(args.size());

    for (const auto& arg : args) {
        argv.push_back(const_cast<char*>(arg.c_str()));
    }

    return xyce.initialize(static_cast<int>(argv.size()), argv.data());
}

bool isSuccessStatus(Xyce::Circuit::Simulator::RunStatus status) {
    return status == Xyce::Circuit::Simulator::SUCCESS || status == Xyce::Circuit::Simulator::DONE;
}

bool fileExists(const std::string& path) {
    std::ifstream f(path);
    return f.good();
}

std::string canonicalizeIfExists(const std::string& path) {
    if (!fileExists(path)) {
        return "";
    }

    char resolved[PATH_MAX];
    if (realpath(path.c_str(), resolved) != nullptr) {
        return std::string(resolved);
    }
    return path;
}

std::string executableDirectory() {
    char exePath[PATH_MAX];
    ssize_t len = readlink("/proc/self/exe", exePath, sizeof(exePath) - 1);
    if (len <= 0) {
        return "";
    }
    exePath[len] = '\0';
    return Utils::directoryName(std::string(exePath));
}

std::string makeAbsolutePath(const std::string& path) {
    if (path.empty() || path[0] == '/') {
        const std::string canonical = canonicalizeIfExists(path);
        return canonical.empty() ? path : canonical;
    }

    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof(cwd)) != nullptr) {
        const std::string fromCwd = Utils::joinPath(std::string(cwd), path);
        const std::string canonical = canonicalizeIfExists(fromCwd);
        if (!canonical.empty()) {
            return canonical;
        }
    }

    const std::string exeDir = executableDirectory();
    if (!exeDir.empty()) {
        const std::string fromExeDir = Utils::joinPath(exeDir, path);
        const std::string canonical = canonicalizeIfExists(fromExeDir);
        if (!canonical.empty()) {
            return canonical;
        }
    }

    if (getcwd(cwd, sizeof(cwd)) == nullptr) {
        return path;
    }
    return Utils::joinPath(std::string(cwd), path);
}

std::string detectGeneratedPrn(const std::string& netlistFile, const std::string& outputSuffix) {
    if (netlistFile.empty()) {
        return "";
    }

    const std::string netlistDir = Utils::directoryName(netlistFile);
    std::string base = netlistFile;
    const std::size_t lastSlash = base.find_last_of('/');
    if (lastSlash != std::string::npos && lastSlash + 1 < base.size()) {
        base = base.substr(lastSlash + 1);
    }

    const std::size_t lastDot = base.find_last_of('.');
    if (lastDot != std::string::npos) {
        base = base.substr(0, lastDot);
    }

    std::vector<std::string> candidates;
    if (!outputSuffix.empty()) {
        candidates.push_back(Utils::joinPath(netlistDir, base + outputSuffix + ".prn"));
    }
    candidates.push_back(Utils::joinPath(netlistDir, base + ".prn"));
    candidates.push_back(Utils::joinPath(netlistDir, "xyce_output.prn"));

    for (const auto& candidate : candidates) {
        if (fileExists(candidate)) {
            return candidate;
        }
    }

    return candidates.empty() ? "" : candidates.front();
}

std::string ensureTrailingNewline(const std::string& value) {
    if (value.empty() || value.back() == '\n') {
        return value;
    }
    return value + "\n";
}

} // namespace

class XyceSimulator::Impl {
public:
    std::string engine;
    std::string netlist_string;
    std::string netlist_file;
    std::string prn_file_path;
    bool netlist_loaded;
    bool verbose;
    TimeStepCallback callback;
    std::string output_suffix;
    std::vector<std::pair<std::string, std::string>> netlist_params;
    std::vector<std::string> plugin_libraries;
    std::vector<std::string> custom_include_files;
    std::vector<std::string> custom_snippets;
    std::vector<std::pair<std::string, std::string>> custom_subcircuits;

    Impl(bool verbose_mode)
        : netlist_loaded(false), verbose(verbose_mode) {
        if (verbose) {
            std::cout << "[Xyce] Setting up Xyce Bindings" << std::endl;
        }
    }
    
    ~Impl() {
        if (netlist_loaded && !netlist_string.empty()) {
            std::remove(netlist_file.c_str());
        }
    }
};


// Basic stub implementation to allow compilation without Xyce.
// Destroy, copy, move and pimpl management are defined in the header for simplicity.
XyceSimulator::XyceSimulator(bool verbose)
    : pimpl_(std::make_unique<Impl>(verbose)) {}
XyceSimulator::~XyceSimulator() = default;
XyceSimulator::XyceSimulator(XyceSimulator&&) noexcept = default;
XyceSimulator& XyceSimulator::operator=(XyceSimulator&&) noexcept = default;

bool XyceSimulator::loadNetlistFromFile(const std::string& filepath) {
    try {
        pimpl_->netlist_file = makeAbsolutePath(filepath);
        pimpl_->netlist_loaded = true;
        pimpl_->engine = "XyceSolver";

        if (pimpl_->verbose) {
            std::cout << "[" << pimpl_->engine << "] Loading netlist from: " << filepath << std::endl;
        }
        
        return true;
        
    } catch (const std::exception& e) {
        last_error_ = std::string("Failed to load netlist: ") + e.what();
        std::cerr << "[" << pimpl_->engine << "] Error: " << last_error_ << std::endl;
        return false;
    }
}

bool XyceSimulator::loadNetlistFromString(const std::string& netlist_content) {
    try {
        const std::string prelude = getCustomPrelude();
        const std::string merged_netlist = prelude.empty() ? netlist_content : prelude + "\n" + netlist_content;

        std::string temp_file = "/tmp/xyce_netlist_" + 
                               std::to_string(std::hash<std::string>{}(merged_netlist)) + 
                               ".cir";
        
        std::ofstream ofs(temp_file);
        if (!ofs.is_open()) {
            last_error_ = "Failed to create temporary netlist file";
            std::cerr << "[" << pimpl_->engine << "] Error: " << last_error_ << std::endl;
            return false;
        }
        
        ofs << merged_netlist;
        ofs.close();
        
        pimpl_->netlist_file = temp_file;
        pimpl_->netlist_string = merged_netlist;
        pimpl_->netlist_loaded = true;
        pimpl_->engine = "Xyce";
        
        if (pimpl_->verbose) {
            std::cout << "[" << pimpl_->engine << "] Loading netlist from string (" 
                      << merged_netlist.length() << " chars)" << std::endl;
        }
        
        return true;
        
    } catch (const std::exception& e) {
        last_error_ = std::string("Failed to load netlist: ") + e.what();
        std::cerr << "[" << pimpl_->engine << "] Error: " << last_error_ << std::endl;
        return false;
    }
}

void XyceSimulator::setOption(const std::string& option, const std::string& value) {
    if (pimpl_->verbose) {
        std::cout << "[" << pimpl_->engine << "] Cannot set options directly in this API layer" << std::endl;
    }
}

void XyceSimulator::setTimeStepCallback(TimeStepCallback callback) {
    pimpl_->callback = std::move(callback);
}

void XyceSimulator::setOutputFileSuffix(const std::string& suffix) {
    pimpl_->output_suffix = suffix;
}

void XyceSimulator::setNetlistParameters(const std::vector<std::pair<std::string, std::string>>& params) {
    pimpl_->netlist_params = params;
}

void XyceSimulator::setPluginLibraries(const std::vector<std::string>& pluginLibraries) {
    pimpl_->plugin_libraries = pluginLibraries;
}

void XyceSimulator::registerSubcircuit(const std::string& name, const std::string& definition) {
    if (definition.empty()) {
        return;
    }

    if (!name.empty()) {
        for (auto& entry : pimpl_->custom_subcircuits) {
            if (entry.first == name) {
                entry.second = definition;
                return;
            }
        }
    }

    pimpl_->custom_subcircuits.push_back(std::make_pair(name, definition));
}

void XyceSimulator::addCustomSnippet(const std::string& snippet) {
    if (!snippet.empty()) {
        pimpl_->custom_snippets.push_back(snippet);
    }
}

void XyceSimulator::addCustomIncludeFile(const std::string& filepath) {
    if (!filepath.empty()) {
        pimpl_->custom_include_files.push_back(makeAbsolutePath(filepath));
    }
}

void XyceSimulator::clearCustomComponents() {
    pimpl_->custom_include_files.clear();
    pimpl_->custom_snippets.clear();
    pimpl_->custom_subcircuits.clear();
}

std::string XyceSimulator::getCustomPrelude() const {
    std::ostringstream out;

    for (const auto& includePath : pimpl_->custom_include_files) {
        out << ".include \"" << includePath << "\"\n";
    }

    for (const auto& snippet : pimpl_->custom_snippets) {
        out << ensureTrailingNewline(snippet);
    }

    for (const auto& subckt : pimpl_->custom_subcircuits) {
        out << ensureTrailingNewline(subckt.second);
    }

    return out.str();
}

std::string XyceSimulator::getPrnFilePath() const {
    if (!pimpl_->prn_file_path.empty()) {
        return pimpl_->prn_file_path;
    }
    
    // Auto-detect based on netlist file name and netlist directory.
    if (!pimpl_->netlist_file.empty()) {
        std::string netlist_dir = Utils::directoryName(pimpl_->netlist_file);
        std::string base_name = pimpl_->netlist_file;

        const std::size_t last_slash = base_name.find_last_of('/');
        if (last_slash != std::string::npos && last_slash + 1 < base_name.size()) {
            base_name = base_name.substr(last_slash + 1);
        }

        const std::size_t last_dot = base_name.find_last_of('.');
        if (last_dot != std::string::npos) {
            base_name = base_name.substr(0, last_dot);
        }

        if (!pimpl_->output_suffix.empty()) {
            base_name += pimpl_->output_suffix;
        }
        
        return Utils::joinPath(netlist_dir, base_name + ".prn");
    }
    
    return "";
}

bool XyceSimulator::exportToCSV(const std::string& prn_file, const std::string& csv_file) const {
    std::string input_file = prn_file;
    if (input_file.empty()) {
        input_file = getPrnFilePath();
    }
    
    if (input_file.empty()) {
        if (pimpl_->verbose) {
            std::cerr << "[Xyce] No .prn file path available" << std::endl;
        }
        return false;
    }
    
    std::ifstream ifs(input_file);
    if (!ifs.is_open()) {
        // Try known/fallback output locations when caller passed a stale relative path.
        std::vector<std::string> fallbackCandidates;
        if (!pimpl_->prn_file_path.empty() && pimpl_->prn_file_path != input_file) {
            fallbackCandidates.push_back(pimpl_->prn_file_path);
        }

        const std::string detected = detectGeneratedPrn(pimpl_->netlist_file, pimpl_->output_suffix);
        if (!detected.empty() && detected != input_file && detected != pimpl_->prn_file_path) {
            fallbackCandidates.push_back(detected);
        }

        for (const auto& candidate : fallbackCandidates) {
            ifs.close();
            ifs.open(candidate);
            if (ifs.is_open()) {
                input_file = candidate;
                break;
            }
        }
    }

    if (!ifs.is_open()) {
        if (pimpl_->verbose) {
            std::cerr << "[Xyce] Failed to open .prn file: " << input_file << std::endl;
        }
        return false;
    }
    
    std::ofstream ofs(csv_file);
    if (!ofs.is_open()) {
        if (pimpl_->verbose) {
            std::cerr << "[Xyce] Failed to create CSV file: " << csv_file << std::endl;
        }
        return false;
    }
    
    try {
        std::string line;
        bool header_written = false;
        
        while (std::getline(ifs, line)) {
            // Skip empty lines
            if (line.empty()) continue;
            
            // Trim whitespace
            size_t start = line.find_first_not_of(" \t\r\n");
            if (start == std::string::npos) continue;
            line = line.substr(start);
            
            // Skip comment lines (starting with *)
            if (line[0] == '*') continue;
            
            // Xyce .prn files have tab/space separated values
            // First non-comment line is typically the header
            std::istringstream iss(line);
            std::string token;
            std::vector<std::string> tokens;
            
            while (iss >> token) {
                tokens.push_back(token);
            }
            
            if (tokens.empty()) continue;
            
            // Write as CSV
            for (size_t i = 0; i < tokens.size(); ++i) {
                if (i > 0) ofs << ",";
                ofs << tokens[i];
            }
            ofs << "\n";
            header_written = true;
        }
        
        ifs.close();
        ofs.close();
        
        if (pimpl_->verbose) {
            std::cout << "[Xyce] Exported to CSV: " << csv_file << std::endl;
        }
        
        return true;
        
    } catch (const std::exception& e) {
        if (pimpl_->verbose) {
            std::cerr << "[Xyce] Error during CSV export: " << e.what() << std::endl;
        }
        return false;
    }
}

SimulationResult XyceSimulator::run() {
    SimulationResult result;
    result.success = false;
    
    if (!pimpl_->netlist_loaded) {
        result.error_message = "No netlist loaded";
        std::cerr << "[" << pimpl_->engine << "] Error: " << result.error_message << std::endl;
        return result;
    }
    
    try {
        if (pimpl_->verbose) {
            std::cout << "[" << pimpl_->engine << "] Starting simulation..." << std::endl;
        }
        
        Xyce::Circuit::Simulator xyce;
        if (!pimpl_->output_suffix.empty()) {
            xyce.setOutputFileSuffix(pimpl_->output_suffix);
        }
        if (!pimpl_->netlist_params.empty()) {
            xyce.setNetlistParameters(pimpl_->netlist_params);
        }
        xyce.setWorkingDirectory(Utils::directoryName(pimpl_->netlist_file));

        const std::vector<std::string> args = buildXyceArgs(pimpl_->netlist_file, "", pimpl_->plugin_libraries);
        Xyce::Circuit::Simulator::RunStatus initStatus = initializeWithArgs(xyce, args);
        if (!isSuccessStatus(initStatus)) {
            result.error_message = "Xyce initialize failed for netlist: " + pimpl_->netlist_file;
            return result;
        }

        Xyce::Circuit::Simulator::RunStatus status = xyce.runSimulation();

        // Track the output file path with fallback detection.
        pimpl_->prn_file_path = detectGeneratedPrn(pimpl_->netlist_file, pimpl_->output_suffix);

        result.success = isSuccessStatus(status);
        
        if (!result.success) {
            result.error_message = "Xyce simulation returned error status";
        }
        
        if (pimpl_->verbose) {
            if (result.success) {
                std::cout << "[" << pimpl_->engine << "] Simulation completed successfully" << std::endl;
            } else {
                std::cerr << "[" << pimpl_->engine << "] " << result.error_message << std::endl;
            }
        }
        
    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = std::string("Simulation exception: ") + e.what();
        std::cerr << "[" << pimpl_->engine << "] " << result.error_message << std::endl;
    }
    
    return result;
}

SimulationResult XyceSimulator::run_output(std::string output_file) {
    SimulationResult result;
    result.success = false;
    
    if (!pimpl_->netlist_loaded) {
        result.error_message = "No netlist loaded";
        std::cerr << "[" << pimpl_->engine << "] Error: " << result.error_message << std::endl;
        return result;
    }
    
    try {
        const std::string resolvedOutputFile = makeAbsolutePath(output_file);

        if (pimpl_->verbose) {
            std::cout << "[" << pimpl_->engine << "] Starting simulation with output to: " << resolvedOutputFile << std::endl;
        }
        
        Xyce::Circuit::Simulator xyce;
        if (!pimpl_->output_suffix.empty()) {
            xyce.setOutputFileSuffix(pimpl_->output_suffix);
        }
        if (!pimpl_->netlist_params.empty()) {
            xyce.setNetlistParameters(pimpl_->netlist_params);
        }
        xyce.setWorkingDirectory(Utils::directoryName(pimpl_->netlist_file));

        const std::vector<std::string> args = buildXyceArgs(pimpl_->netlist_file, resolvedOutputFile, pimpl_->plugin_libraries);
        Xyce::Circuit::Simulator::RunStatus initStatus = initializeWithArgs(xyce, args);
        if (!isSuccessStatus(initStatus)) {
            result.error_message = "Xyce initialize failed for netlist: " + pimpl_->netlist_file;
            return result;
        }

        Xyce::Circuit::Simulator::RunStatus status = xyce.runSimulation();

        // Track the output file path
        if (!resolvedOutputFile.empty()) {
            pimpl_->prn_file_path = resolvedOutputFile;
        } else {
            pimpl_->prn_file_path = getPrnFilePath();
        }

        result.success = isSuccessStatus(status);
        
        if (!result.success) {
            result.error_message = "Xyce simulation returned error status";
        }
        
        if (pimpl_->verbose) {
            if (result.success) {
                std::cout << "[" << pimpl_->engine << "] Simulation completed successfully" << std::endl;
            } else {
                std::cerr << "[" << pimpl_->engine << "] " << result.error_message << std::endl;
            }
        }
        
    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = std::string("Simulation exception: ") + e.what();
        std::cerr << "[" << pimpl_->engine << "] " << result.error_message << std::endl;
    }

    return result;
}

bool XyceSimulator::isReady() const {
    return pimpl_->netlist_loaded;
}

std::string XyceSimulator::getLastError() const {
    return last_error_;
}

}

#endif // XYCE_AVAILABLE
