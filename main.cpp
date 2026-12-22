#include "as_graph.h"
#include <iostream>
#include <string>
#include <cstring>

int main(int argc, char* argv[]) {
    std::string relationships_file;
    std::string announcements_file;
    std::string rov_asns_file;
    std::string output_file = "ribs.csv";  // Default output

    // Parse command-line arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--relationships") == 0 && i + 1 < argc) {
            relationships_file = argv[++i];
        } else if (strcmp(argv[i], "--announcements") == 0 && i + 1 < argc) {
            announcements_file = argv[++i];
        } else if (strcmp(argv[i], "--rov-asns") == 0 && i + 1 < argc) {
            rov_asns_file = argv[++i];
        } else if (strcmp(argv[i], "--output") == 0 && i + 1 < argc) {
            output_file = argv[++i];
        } else {
            std::cerr << "Unknown argument: " << argv[i] << std::endl;
            std::cerr << "Usage: " << argv[0]
                      << " --relationships <file> --announcements <file> --rov-asns <file> [--output <file>]"
                      << std::endl;
            return 1;
        }
    }

    // Validate required arguments
    if (relationships_file.empty() || announcements_file.empty() || rov_asns_file.empty()) {
        std::cerr << "Error: Missing required arguments" << std::endl;
        std::cerr << "Usage: " << argv[0]
                  << " --relationships <file> --announcements <file> --rov-asns <file> [--output <file>]"
                  << std::endl;
        return 1;
    }

    try {
        ASGraph graph;

        std::cout << "Parsing AS relationships from " << relationships_file << "..." << std::endl;
        graph.parse_data(relationships_file);
        std::cout << "Graph size: " << graph.size() << " ASes" << std::endl;

        std::cout << "Checking for cycles..." << std::endl;
        if (graph.has_provider_cycle() || graph.has_customer_cycle()) {
            std::cerr << "Error: Graph contains cycles!" << std::endl;
            return 1;
        }

        std::cout << "Parsing ROV ASNs from " << rov_asns_file << "..." << std::endl;
        graph.parse_rov_asns(rov_asns_file);

        std::cout << "Flattening graph..." << std::endl;
        graph.flatten_graph();

        std::cout << "Seeding announcements from " << announcements_file << "..." << std::endl;
        graph.seed_announcements(announcements_file);

	std::cout << "Propagating announcements..." << std::endl;
	graph.propagate_anns();

	std::cout << "Writing output to " << output_file << "..." << std::endl;

	graph.write_to_ribs_csv(output_file);

        std::cout << "Done! Output written to " << output_file << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
