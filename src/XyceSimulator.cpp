/**
 * @file XyceSimulator.cpp
 * @brief Implementation of Xyce wrapper class
 * Xyce's C++ API wrapper to provide a modern C++ interface
 */
#define XYCE_AVAILABLE

#include "XyceSimulator.h"

#ifdef XYCE_AVAILABLE

#include <iostream>
#include <fstream>
#include <sstream>
#include <cstring>
#include <vector>

#include <N_CIR_Xyce.h>

namespace XyceSolver {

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

    Impl(bool verbose_mode)
        : netlist_loaded(false), verbose(verbose_mode) {
        if (verbose) {
            std::cout << "[Xyce] Setting up Xyce integration wrapper" << std::endl;
        }
    }
    
    ~Impl() {
        if (netlist_loaded && !netlist_string.empty()) {
            std::remove(netlist_file.c_str());
        }
    }
};



XyceSimulator::XyceSimulator(bool verbose)
    : pimpl_(std::make_unique<Impl>(verbose)) {}


XyceSimulator::~XyceSimulator() = default;

XyceSimulator::XyceSimulator(XyceSimulator&&) noexcept = default;
XyceSimulator& XyceSimulator::operator=(XyceSimulator&&) noexcept = default;

bool XyceSimulator::loadNetlistFromFile(const std::string& filepath) {
    try {
        pimpl_->netlist_file = filepath;
        pimpl_->netlist_loaded = true;
        pimpl_->engine = "Xyce";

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
        std::string temp_file = "/tmp/xyce_netlist_" + 
                               std::to_string(std::hash<std::string>{}(netlist_content)) + 
                               ".cir";
        
        std::ofstream ofs(temp_file);
        if (!ofs.is_open()) {
            last_error_ = "Failed to create temporary netlist file";
            std::cerr << "[" << pimpl_->engine << "] Error: " << last_error_ << std::endl;
            return false;
        }
        
        ofs << netlist_content;
        ofs.close();
        
        pimpl_->netlist_file = temp_file;
        pimpl_->netlist_string = netlist_content;
        pimpl_->netlist_loaded = true;
        pimpl_->engine = "Xyce";
        
        if (pimpl_->verbose) {
            std::cout << "[" << pimpl_->engine << "] Loading netlist from string (" 
                      << netlist_content.length() << " chars)" << std::endl;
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

std::string XyceSimulator::getPrnFilePath() const {
    if (!pimpl_->prn_file_path.empty()) {
        return pimpl_->prn_file_path;
    }
    
    // Auto-detect based on netlist file name
    if (!pimpl_->netlist_file.empty()) {
        // Extract base name without extension
        std::string base_name = pimpl_->netlist_file;
        size_t last_slash = base_name.find_last_of('/');
        if (last_slash != std::string::npos) {
            base_name = base_name.substr(last_slash + 1);
        }
        size_t last_dot = base_name.find_last_of('.');
        if (last_dot != std::string::npos) {
            base_name = base_name.substr(0, last_dot);
        }
        
        // Xyce outputs to current directory with .prn extension
        return base_name + ".prn";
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
        
        std::vector<const char*> args;
        args.push_back("Xyce");
        args.push_back(pimpl_->netlist_file.c_str());
        
        Xyce::Circuit::Simulator xyce;
        if (!pimpl_->output_suffix.empty()) {
            xyce.setOutputFileSuffix(pimpl_->output_suffix);
        }
        if (!pimpl_->netlist_params.empty()) {
            xyce.setNetlistParameters(pimpl_->netlist_params);
        }
        Xyce::Circuit::Simulator::RunStatus status = xyce.run((int)args.size(), const_cast<char**>(args.data()));

        // Track the output file path
        pimpl_->prn_file_path = getPrnFilePath();

        result.success = (status == Xyce::Circuit::Simulator::DONE || status == Xyce::Circuit::Simulator::SUCCESS);
        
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
        if (pimpl_->verbose) {
            std::cout << "[" << pimpl_->engine << "] Starting simulation with output to: " << output_file << std::endl;
        }
        
        std::vector<const char*> args;
        args.push_back("Xyce");
        args.push_back(pimpl_->netlist_file.c_str());

        // Add output file argument if specified
        std::string output_arg = "-o";
        args.push_back(output_arg.c_str());
        args.push_back(output_file.c_str());

        Xyce::Circuit::Simulator xyce;
        if (!pimpl_->output_suffix.empty()) {
            xyce.setOutputFileSuffix(pimpl_->output_suffix);
        }
        if (!pimpl_->netlist_params.empty()) {
            xyce.setNetlistParameters(pimpl_->netlist_params);
        }
        Xyce::Circuit::Simulator::RunStatus status = xyce.run((int)args.size(), const_cast<char**>(args.data()));

        // Track the output file path
        if (output_file != "xyce_output.prn") {
            pimpl_->prn_file_path = output_file;
        } else {
            pimpl_->prn_file_path = getPrnFilePath();
        }

        result.success = (status == Xyce::Circuit::Simulator::DONE || status == Xyce::Circuit::Simulator::SUCCESS);
        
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
