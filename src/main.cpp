/**
* @file main.cpp
* @brief Main entry point - Xyce circuit simulation examples
*
*
Author:  IDIRENE Daris
*/

#include "main.h"
#include "XyceSimulator.h"

void print_version() {
    std::cout << "===========================================\n";
    std::cout << "  XyceSolver Practical Study\n";
    std::cout << "  Version: " << XYCESOLVER_VERSION_MAJOR << "."
              << XYCESOLVER_VERSION_MINOR << "."
              << XYCESOLVER_VERSION_PATCH << "\n";
    std::cout << "===========================================\n";
    std::cout << "\n";
    std::cout << "This project is for learning Xyce circuit simulation.\n";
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
            if (sim.exportToCSV(output_file, csv_file)) {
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

#ifdef XYCE_AVAILABLE
    std::cout << "Xyce Library: AVAILABLE ✓\n\n";
    
    // Example 1: Simple amplifier from netlist string
    run_simple_amplifier_example();
    
    // Example 2: Load from file (if provided as argument)
    if (argc > 1) {
        run_file_based_example(argv[1]);
    }
    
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
