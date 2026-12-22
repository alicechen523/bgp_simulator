#pragma once
#include <vector>
#include <cstdint>
#include <unordered_map>
#include <memory>
#include <string>
#include <unordered_set>
#include <functional>
#include "policy.h"
#include <queue>
#include <algorithm>

using std::string, std::vector, std::unique_ptr;

struct AS { // nodes in the graph
	uint32_t asn;
	vector<AS*> providers;
	vector<AS*> customers;
	vector<AS*> peers;
	int propagation_rank;
	std::unique_ptr<Policy> policy;
	explicit AS(const int& id) : asn(id), propagation_rank(-1) {
		policy = std::make_unique<BGP>();
	}
};

class ASGraph {
	std::unordered_map<uint32_t, unique_ptr<AS>> graph;
	vector<vector<AS*>> propagation_ranks; // flattened graph
	void propagate_up();
        void propagate_across();
        void propagate_down();
public:
	void parse_data(const string& path);
	AS* get_or_create_AS(const uint32_t& asn);
	void add_relationship(const uint32_t& as1, const uint32_t& as2, int type);
	bool has_provider_cycle();
	bool has_customer_cycle();
	bool dfs(AS* node, std::unordered_set<uint32_t>& visited, std::unordered_set<uint32_t>& visiting, std::function<const vector<AS*>&(AS*)> get_edges);  
	uint32_t size() const;

	void seed_announcements(const string& path);
	void flatten_graph();
	void propagate_anns();
	bool has_loop(const Announcement& ann, uint32_t asn);
	void write_to_ribs_csv(const string& path);
	void parse_rov_asns(const string& path);
	void debug_as_rib(uint32_t asn) const;
};
