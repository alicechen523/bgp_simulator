#include <gtest/gtest.h>
#include "../as_graph.h"
#include <iostream>
#include <fstream>

using std::cout, std::endl;

TEST(PropTest, OneAnn) {
	ASGraph graph;
	graph.parse_data("testing/test_file2.csv");

	EXPECT_EQ(graph.size(), 3);
	graph.flatten_graph();
	graph.seed_announcements("testing/test_anns.csv");

	graph.propagate_anns();
	graph.write_to_ribs_csv("testing/test_ribs.csv");

	std::ifstream output("testing/test_ribs.csv");
	std::string line;
	std::vector<std::string> lines;
	std::getline(output, line); // skipping header
	while (std::getline(output, line)) {
		lines.push_back(line);
	}

    	// 3 lines (one per AS)
    	EXPECT_EQ(lines.size(), 3);

    	// check each AS has the announcement
    	bool found_as1 = false, found_as2 = false, found_as3 = false;

    	for (const auto& l : lines) {
		if (l.find("1,1.2.0.0/16,\"(1, 2, 3,)\"") != std::string::npos)
			found_as1 = true;
		if (l.find("2,1.2.0.0/16,\"(2, 3,)\"") != std::string::npos)
            		found_as2 = true;
        	if (l.find("3,1.2.0.0/16,\"(3,)\"") != std::string::npos)
            		found_as3 = true;
	}

    	EXPECT_TRUE(found_as1);
    	EXPECT_TRUE(found_as2);
    	EXPECT_TRUE(found_as3);
}

// Test 2: Multiple announcements from same origin
TEST(PropTest, MultipleAnns) {
    ASGraph graph;
    graph.parse_data("testing/test_file2.csv");
    graph.flatten_graph();
    graph.seed_announcements("testing/test_anns_multiple.csv");

    graph.propagate_anns();
    graph.write_to_ribs_csv("testing/test_ribs_multiple.csv");

    std::ifstream output("testing/test_ribs_multiple.csv");
    std::string line;
    std::getline(output, line); // Skip header

    int count = 0;
    while (std::getline(output, line)) {
        count++;
    }

    // Each AS should have 2 prefixes
    EXPECT_EQ(count, 6);
}

// Test 3: Peer relationships
TEST(PropTest, PeerRelationships) {
    ASGraph graph;
    graph.parse_data("testing/test_peers.csv");
    graph.flatten_graph();
    graph.seed_announcements("testing/test_anns_peers.csv");

    graph.propagate_anns();
    graph.write_to_ribs_csv("testing/test_ribs_peers.csv");

    std::ifstream output("testing/test_ribs_peers.csv");
    std::string line;
    std::getline(output, line); // Skip header

    std::set<std::string> paths;
    while (std::getline(output, line)) {
        paths.insert(line);
    }

    // AS1 and AS2 are peers, AS3 is customer of AS1
    // AS1 should NOT learn AS2's routes (peer doesn't export peer routes)
    // AS2 should learn AS1's customer routes (AS3)
    bool as1_has_own = false;
    bool as2_has_as3_route = false;

    for (const auto& p : paths) {
        if (p.find("1,") != std::string::npos && p.find("(1, 3,)") != std::string::npos)
            as1_has_own = true;
        if (p.find("2,") != std::string::npos && p.find("(2, 1, 3,)") != std::string::npos)
            as2_has_as3_route = true;
    }

    EXPECT_TRUE(as1_has_own);
    EXPECT_TRUE(as2_has_as3_route);
}

// Test 4: Path selection based on relationship preference
TEST(PropTest, RelationshipPreference) {
    ASGraph graph;
    graph.parse_data("testing/test_preference.csv");
    graph.flatten_graph();
    graph.seed_announcements("testing/test_anns_preference.csv");
    
    graph.propagate_anns();
    graph.write_to_ribs_csv("testing/test_ribs_preference.csv");
    
    std::ifstream output("testing/test_ribs_preference.csv");
    std::string line;
    std::getline(output, line); // Skip header
    
    // AS1 should prefer customer route over provider route
    bool found_customer_path = false;
    while (std::getline(output, line)) {
        if (line.find("1,") != std::string::npos) {
            // Should choose shorter customer path, not longer provider path
            if (line.find("(1, 2, 4,)") != std::string::npos)
                found_customer_path = true;
        }
    }
    
    EXPECT_TRUE(found_customer_path);
}

// Test 5: ROV filtering
TEST(PropTest, ROVFiltering) {
    ASGraph graph;
    graph.parse_data("testing/test_file2.csv");
    graph.parse_rov_asns("testing/test_rov_asns.csv");
    graph.flatten_graph();
    graph.seed_announcements("testing/test_anns_rov.csv");

    graph.propagate_anns();
    graph.write_to_ribs_csv("testing/test_ribs_rov.csv");

    std::ifstream output("testing/test_ribs_rov.csv");
    std::string line;
    std::getline(output, line); // Skip header

    std::vector<std::string> lines;
    while (std::getline(output, line)) {
        lines.push_back(line);
    }

    // AS3 should have both announcements (it's the origin)
    // AS2 deploys ROV and should reject invalid announcement
    // AS1 won't get invalid because AS2 filtered it
    bool as3_has_valid = false;
    bool as3_has_invalid = false;
    bool as2_has_valid = false;
    bool as2_has_invalid = false;
    bool as1_has_valid = false;
    bool as1_has_invalid = false;

    for (const auto& l : lines) {
        if (l.find("3,") != std::string::npos && l.find("1.2.0.0/16") != std::string::npos)
            as3_has_valid = true;
        if (l.find("3,") != std::string::npos && l.find("10.0.0.0/8") != std::string::npos)
            as3_has_invalid = true;
        if (l.find("2,") != std::string::npos && l.find("1.2.0.0/16") != std::string::npos)
            as2_has_valid = true;
        if (l.find("2,") != std::string::npos && l.find("10.0.0.0/8") != std::string::npos)
            as2_has_invalid = true;
        if (l.find("1,") != std::string::npos && l.find("1.2.0.0/16") != std::string::npos)
            as1_has_valid = true;
        if (l.find("1,") != std::string::npos && l.find("10.0.0.0/8") != std::string::npos)
            as1_has_invalid = true;
    }

    EXPECT_TRUE(as3_has_valid);   // Origin has valid
    EXPECT_TRUE(as3_has_invalid); // Origin has invalid (doesn't filter its own)
    EXPECT_TRUE(as2_has_valid);   // AS2 accepts valid
    EXPECT_FALSE(as2_has_invalid); // AS2 with ROV rejects invalid
    EXPECT_TRUE(as1_has_valid);   // AS1 gets valid through AS2
    EXPECT_FALSE(as1_has_invalid); // AS1 doesn't get invalid (AS2 filtered it)
}

// Test 6: Path length preference
TEST(PropTest, PathLengthPreference) {
    ASGraph graph;
    graph.parse_data("testing/test_path_length.csv");
    graph.flatten_graph();
    graph.seed_announcements("testing/test_anns_path.csv");

    graph.propagate_anns();
    graph.write_to_ribs_csv("testing/test_ribs_path.csv");

    std::ifstream output("testing/test_ribs_path.csv");
    std::string line;
    std::getline(output, line); // Skip header

    // AS1 receives same prefix via two paths, should prefer shorter
    bool found_short_path = false;
    while (std::getline(output, line)) {
        if (line.find("1,") != std::string::npos) {
            // Should be shorter path (1, 2, 5) not (1, 3, 4, 5)
            if (line.find("(1, 2, 5,)") != std::string::npos)
                found_short_path = true;
        }
    }

    EXPECT_TRUE(found_short_path);
}
