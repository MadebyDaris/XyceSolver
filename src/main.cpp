    /**
    * @file main.cpp
    * @brief Main entry point - Xyce circuit simulation examples
    *
    *
    Author:  IDIRENE Daris
    */

#include "main.h"
#include "SimulationManager.h"
#include "XyceSimulator.h"

#include <map>
#include <unordered_map>

namespace {

enum class CliOption {
    Help,
    Batch,
    Netlist,
    Outdir,
    Prefix,
    SimLength,
    Analysis,
    Param,
    Plugin,
    InspectComponents,
    Unknown
};

CliOption parseOption(const std::string& arg) {
    static const std::unordered_map<std::string, CliOption> optionMap = {
        {"--help", CliOption::Help},
        {"-h", CliOption::Help},
        {"--batch", CliOption::Batch},
        {"--netlist", CliOption::Netlist},
        {"--outdir", CliOption::Outdir},
        {"--prefix", CliOption::Prefix},
        {"--sim-length", CliOption::SimLength},
        {"--analysis", CliOption::Analysis},
        {"--param", CliOption::Param},
        {"--plugin", CliOption::Plugin},
        {"--inspect-components", CliOption::InspectComponents}
    };

    const auto it = optionMap.find(arg);
    if (it == optionMap.end()) {
        return CliOption::Unknown;
    }
    return it->second;
}

#ifdef XYCE_AVAILABLE
bool needsValue(CliOption option) {
    switch (option) {
        case CliOption::Batch:
        case CliOption::Netlist:
        case CliOption::Outdir:
        case CliOption::Prefix:
        case CliOption::SimLength:
        case CliOption::Analysis:
        case CliOption::Param:
        case CliOption::Plugin:
        case CliOption::InspectComponents:
            return true;
        case CliOption::Help:
        case CliOption::Unknown:
        default:
            return false;
    }
}
#endif

void print_component_inspection(const std::vector<XyceSolver::Component>& components) {
    std::cout << "Detected components: " << components.size() << "\n";
    for (const auto& component : components) {
        std::cout << "- " << component.instanceName
                  << " kind=" << XyceSolver::toString(component.kind)
                  << " model=" << component.modelOrSubtype
                  << " at " << component.sourceFile << ":" << component.lineNumber;

        if (component.recognizedSubcircuit) {
            std::cout << " subckt=" << component.recognizedSubcircuitName
                      << " from " << component.recognizedSubcircuitFile;
        }
        std::cout << "\n";

        if (!component.characteristics.empty()) {
            std::cout << "  characteristics:";
            bool first = true;
            for (const auto& kv : component.characteristics) {
                std::cout << (first ? " " : ", ") << kv.first << "=" << kv.second;
                first = false;
            }
            std::cout << "\n";
        }
    }
}

bool run_component_inspection_mode(int argc, char* argv[]) {
    std::string inspectPath;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (parseOption(arg) == CliOption::InspectComponents && i + 1 < argc) {
            inspectPath = argv[++i];
        }
    }

    if (inspectPath.empty()) {
        return false;
    }

    XyceSolver::SimulationManager manager(/*verbose=*/false);
    std::vector<XyceSolver::Component> components;
    std::string errorMessage;
    if (!manager.inspectComponents(inspectPath, components, errorMessage)) {
        std::cerr << "Component inspection failed: " << errorMessage << "\n";
        return false;
    }

    std::cout << "Component inspection for: " << inspectPath << "\n";
    print_component_inspection(components);
    return true;
}

#ifdef XYCE_AVAILABLE
void print_usage() {
    std::cout << "Usage:\n";
    std::cout << "  XyceSolver                        # run built-in examples\n";
    std::cout << "  XyceSolver <netlist.cir>          # legacy file-based mode\n";
    std::cout << "  XyceSolver --inspect-components <netlist.cir>  # parse netlist components and subcircuits\n";
    std::cout << "  XyceSolver --batch <config.json>  # run batch config\n";
    std::cout << "  XyceSolver --netlist <file> [--outdir dir] [--prefix name] [--sim-length tag] [--analysis auto|transient|ac|dc] [--param K=V ...] [--plugin path ...]\n";
}

bool parseKeyValue(const std::string& input, std::string& key, std::string& value) {
    const std::size_t eqPos = input.find('=');
    if (eqPos == std::string::npos || eqPos == 0 || eqPos + 1 >= input.size()) {
        return false;
    }
    key = input.substr(0, eqPos);
    value = input.substr(eqPos + 1);
    return true;
}

bool run_cli_mode(int argc, char* argv[]) {
    std::string batchConfigPath;
    std::string netlistPath;
    std::string outputDirectory = "build";
    std::string outputPrefix = "run";
    std::string simulationLengthTag;
    XyceSolver::AnalysisType analysisType = XyceSolver::AnalysisType::Auto;
    std::map<std::string, std::string> parameters;
    std::vector<std::string> pluginLibraries;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const CliOption option = parseOption(arg);
        if (option == CliOption::Unknown) {
            if (arg.rfind("--", 0) == 0) {
                std::cerr << "Unknown option: " << arg << "\n";
                print_usage();
                return false;
            }
            netlistPath = arg;
            continue;
        }

        if (option == CliOption::Help) {
            print_usage();
            return true;
        }

        if (needsValue(option) && i + 1 >= argc) {
            std::cerr << "Missing value for option: " << arg << "\n";
            return false;
        }

        switch (option) {
            case CliOption::Batch:
                batchConfigPath = argv[++i];
                break;
            case CliOption::Netlist:
                netlistPath = argv[++i];
                break;
            case CliOption::Outdir:
                outputDirectory = argv[++i];
                break;
            case CliOption::Prefix:
                outputPrefix = argv[++i];
                break;
            case CliOption::SimLength:
                simulationLengthTag = argv[++i];
                break;
            case CliOption::Analysis:
                analysisType = XyceSolver::parseAnalysisType(argv[++i]);
                break;
            case CliOption::Param: {
                std::string key;
                std::string value;
                if (!parseKeyValue(argv[++i], key, value)) {
                    std::cerr << "Invalid parameter format. Use --param KEY=VALUE\n";
                    return false;
                }
                parameters[key] = value;
                break;
            }
            case CliOption::Plugin:
                pluginLibraries.push_back(argv[++i]);
                break;
            case CliOption::InspectComponents:
                ++i;
                break;
            case CliOption::Help:
            case CliOption::Unknown:
            default:
                break;
        }
    }

    XyceSolver::SimulationManager manager(/*verbose=*/true);

    if (!batchConfigPath.empty()) {
        XyceSolver::BatchRunSummary summary;
        std::string errorMessage;
        if (!manager.runBatchFromFile(batchConfigPath, summary, errorMessage)) {
            std::cerr << "Batch execution failed: " << errorMessage << "\n";
            return false;
        }

        std::cout << "Batch completed. total=" << summary.runs.size()
                  << " success=" << summary.successCount()
                  << " failed=" << summary.failureCount() << "\n";
        return summary.failureCount() == 0;
    }

    if (!netlistPath.empty()) {
        const auto run = manager.runSingle(
            netlistPath,
            outputDirectory,
            outputPrefix,
            simulationLengthTag,
            parameters,
            pluginLibraries,
            analysisType
        );
        if (!run.success) {
            std::cerr << "Run failed: " << run.errorMessage << "\n";
            return false;
        }

        std::cout << "Run completed.\n";
        std::cout << "  PRN: " << run.outputPrnFile << "\n";
        std::cout << "  CSV: " << run.outputCsvFile << "\n";
        std::cout << "  META: " << run.metadataFile << "\n";
        return true;
    }

    return false;
}
#endif

} // namespace

void print_version() {
    std::cout << "===========================================\n";
    std::cout << "  XyceSolver Practical Study\n";
    std::cout << "  Version: " << XYCESOLVER_VERSION_MAJOR << "."
              << XYCESOLVER_VERSION_MINOR << "."
              << XYCESOLVER_VERSION_PATCH << "\n";
    std::cout << "===========================================\n";
    std::cout << "\n";
    std::cout << "This project is gives bindings for Xyce circuit simulation.\n";
    std::cout << "Xyce is Sandia National Laboratories' parallel circuit simulator.\n";
    std::cout << "===========================================\n";
}

#ifdef XYCE_AVAILABLE
void run_simple_amplifier_example() {
    std::cout << "\n--- Simple Common-Source Amplifier Example ---\n\n";

    // SPICE netlist for a simple common-source amplifier
    std::string netlist = R"(
* Simple Common-Source MOSFET Amplifier
* Input signal
vin in 0 SIN(0 0.1 1k)

* MOSFET M1 (NMOS)
m1 out in 0 0 nmos w=10u l=1u

* Load resistor
rd vdd out 10k

* Supply voltage
vdd vdd 0 DC 5

* Model definitions
.model nmos nmos level=1 vto=1 kp=100u

* Analysis
.tran 1u 10m
.print tran v(out) v(in)
.end
)";

    try {
        // Create simulator instance
        XyceSolver::XyceSimulator sim(/*verbose=*/true);

        // Load netlist from string
        if (!sim.loadNetlistFromString(netlist)) {
            std::cerr << "Failed to load netlist: " << sim.getLastError() << "\n";
            return;
        }

        // Set simulation options
        sim.setOption("TEMP", "27");
        sim.setOption("RELTOL", "1e-6");

        sim.setOutputFileSuffix("_results");

        // Run simulation
        auto result = sim.run();

        if (result.success) {
            std::cout << "✓ Simulation completed successfully!\n";
            
            // Export to CSV for Julia plotting
            std::string csv_file = "amplifier_results.csv";
            if (sim.exportToCSV("", csv_file)) {
                std::cout << "✓ Results exported to: " << csv_file << "\n";
            }
        } else {
            std::cerr << "✗ Simulation failed: " << result.error_message << "\n";
        }

    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << "\n";
    }
}

void run_file_based_example(const std::string& netlist_file) {
    std::cout << "\n--- File-Based Simulation Example ---\n\n";

    try {
        // Create simulator with verbose output
        XyceSolver::XyceSimulator sim(/*verbose=*/true);

        // Load netlist from file
        if (!sim.loadNetlistFromFile(netlist_file)) {
            std::cerr << "Failed to load netlist file: " << sim.getLastError() << "\n";
            return;
        }

        // Set output suffix
        sim.setOutputFileSuffix("_output");

        // Run simulation and save to specific file
        std::string output_file = "circuit_output.prn";
        auto result = sim.run_output(output_file);

        if (result.success) {
            std::cout << "✓ File-based simulation completed successfully!\n";
            
            // Export to CSV for Julia plotting
            std::string csv_file = "circuit_results.csv";
            if (sim.exportToCSV(sim.getPrnFilePath(), csv_file)) {
                std::cout << "✓ Results exported to: " << csv_file << "\n";
                std::cout << "✓ PRN file path: " << sim.getPrnFilePath() << "\n";
            }
        } else {
            std::cerr << "✗ Simulation failed: " << result.error_message << "\n";
        }

    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << "\n";
    }
}
#endif // XYCE_AVAILABLE

int main([[maybe_unused]] int argc, [[maybe_unused]] char* argv[]) {
    print_version();

    if (argc > 1 && run_component_inspection_mode(argc, argv)) {
        return 0;
    }
    if (argc > 1 && std::string(argv[1]) == "--inspect-components") {
        return 1;
    }

#ifdef XYCE_AVAILABLE
    std::cout << "Xyce Library: AVAILABLE ✓\n\n";

    if (argc > 1) {
        return run_cli_mode(argc, argv) ? 0 : 1;
    }
    
    // Example 1: Simple amplifier from netlist string
    run_simple_amplifier_example();
    
    std::cout << "\n===========================================\n";
    std::cout << "  Examples completed!\n";
    std::cout << "===========================================\n";
    
#else
    std::cout << "Xyce Library: NOT AVAILABLE ✗\n\n";
    std::cout << "To enable Xyce support:\n";
    std::cout << "  1. Build Xyce: ./scripts/build_xyce.sh <source> <install-prefix> [shared|static]\n";
    std::cout << "  2. Reconfigure: cmake -DXYCE_ROOT=<path> [-DXYCE_LINK_STATIC=ON] ..\n";
    std::cout << "  3. Rebuild: make\n";
    std::cout << "===========================================\n";
#endif

    return 0;
}
