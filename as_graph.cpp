#include "as_graph.h"
#include <iostream>
#include <string>
#include <fstream>
#include <sstream>

using std::string, std::shared_ptr, std::cout, std::endl;

void ASGraph::parse_data(const string& path) {
	std::ifstream file(path);
	if (!file) 
		throw std::runtime_error("Could not open file");
	string line;

	while (std::getline(file, line)) {
		// skip empty lines and comments
		if (line.empty() || line[0] == '#')
			continue;
		// parsing
		std::istringstream iss(line);
		string as1, as2, rel, source;
		
		if (!std::getline(iss, as1, '|') || !std::getline(iss, as2, '|') || !std::getline(iss, rel, '|')) {
			std::cerr << "Malformed line: " << line << endl;
			continue;
		}
		std::getline(iss, source, '|');

		try {
			uint32_t x = std::stoul(as1);
			uint32_t y = std::stoul(as2);
			int r = std::stoi(rel);
			int8_t relationship = static_cast<int8_t>(r);
			add_relationship(x, y, relationship);
		} catch (const std::exception& e) {
			std::cerr << "Pase error in line: " << line << " (" << e.what() << ")" << endl;
			continue;
		}
	}
}

void ASGraph::add_relationship(const uint32_t& asn1, const uint32_t& asn2, int type) {
	AS* as1_ptr = get_or_create_AS(asn1);
	AS* as2_ptr = get_or_create_AS(asn2);

	if (type == -1) { // provider customer relationship
		as1_ptr->customers.push_back(as2_ptr);
		as2_ptr->providers.push_back(as1_ptr);
	}
	else if (type == 0) { // peer relationship
		as1_ptr->peers.push_back(as2_ptr);
		as2_ptr->peers.push_back(as1_ptr);
	}
}

AS* ASGraph::get_or_create_AS(const uint32_t& asn) {
        if (graph.find(asn) == graph.end()) {
		auto node = std::make_unique<AS>(asn);
		AS* node_ptr = node.get();
		graph[asn] = std::move(node);
		return node_ptr;
        } else
                return graph.find(asn)->second.get(); // returns (value) lists of pointers of AS with the asn passed in
}

bool ASGraph::dfs(AS* node, std::unordered_set<uint32_t>& visited, std::unordered_set<uint32_t>& visiting, std::function<const vector<AS*>&(AS*)> get_edges) {
	if (visited.find(node->asn) != visited.end())
		return false;  
	if (visiting.find(node->asn) != visiting.end())
		return true; 
	// first instance of node 
	visiting.insert(node->asn);
	for (AS* edge: get_edges(node)) {
		if (dfs(edge, visited, visiting, get_edges))
			return true;
	}
	visiting.erase(node->asn);
	visited.insert(node->asn);
	return false;
}

bool ASGraph::has_provider_cycle() {
	std::unordered_set<uint32_t> visited;
	std::unordered_set<uint32_t> visiting;

	for (auto& hash: graph) {
		AS* node = hash.second.get(); // gets pointer to each node
		if (dfs(node, visited, visiting, [](AS* n)->const vector<AS*>& {return n->providers;})) {
			std::cerr << "Provider cycle at ASN " << node->asn << endl;
			return true;
		}
	}
	return false;
}

bool ASGraph::has_customer_cycle() {
	std::unordered_set<uint32_t> visited;
        std::unordered_set<uint32_t> visiting;

        for (auto& hash: graph) {
                AS* node = hash.second.get(); // gets pointer to each node
                if (dfs(node, visited, visiting, [](AS* n)->const vector<AS*>& {return n->customers;})) {
                        std::cerr << "Customer cycle at ASN " << node->asn << endl;
                        return true;
                }
        }
        return false;
}

uint32_t ASGraph::size() const {
	return graph.size();
}

void ASGraph::seed_announcements(const string& path) {
	std::ifstream file(path);
	if (!file)                                                                          throw std::runtime_error("Could not open file");                    string line;
	std::getline(file, line);

	while (std::getline(file, line)) {
		if (line.empty())
			continue;

		std::istringstream iss(line);
		string asn_str, prefix, rov_bool;
		std::getline(iss, asn_str, ',');
		std::getline(iss, prefix, ',');
		std::getline(iss, rov_bool, ',');

		uint32_t asn = std::stoul(asn_str);
		auto trim = [](std::string s) {
    			size_t start = s.find_first_not_of(" \t\r\n");
			size_t end   = s.find_last_not_of(" \t\r\n");
			if (start == std::string::npos) return std::string{};
			return s.substr(start, end - start + 1);
		};
		
		rov_bool = trim(rov_bool);
		std::transform(rov_bool.begin(), rov_bool.end(), rov_bool.begin(),[](unsigned char c){ return std::tolower(c); });

		bool rov_invalid = (rov_bool == "true" || rov_bool == "True");
		Announcement ann(prefix, asn, rov_invalid);
		AS* node = get_or_create_AS(asn);
		node->policy->seed(ann);
	}
}

void ASGraph::flatten_graph() {
	// assigning rank 0 to all nodes wihtout customers
	std::queue<AS*> to_process;

	for (auto& [asn, as_ptr]: graph) {
		AS* node = as_ptr.get();
		if (node->customers.empty()) {
			node->propagation_rank = 0;
			to_process.push(node);
		}
	}

	// BFS to assign ranks
	while (!to_process.empty()) {
		AS* current = to_process.front();
		to_process.pop();

		for (AS* provider: current->providers) {
			if (provider->propagation_rank < current->propagation_rank + 1) {
				provider->propagation_rank = current->propagation_rank + 1;
				to_process.push(provider);
			}
		}
	}

	// finding max rank to send announcements back down
	int max_rank = 0;
	for (const auto& [asn, as_ptr]: graph)
		max_rank = std::max(max_rank, as_ptr->propagation_rank);

	propagation_ranks.resize(max_rank + 1);
	for (const auto& [asn, as_ptr]: graph) {
		AS* node = as_ptr.get();
		if (node->propagation_rank >= 0)
			propagation_ranks[node->propagation_rank].push_back(node);
	}
}

void ASGraph::propagate_anns() {
	propagate_up();
	propagate_across();
	propagate_down();

	cout << "Final processing pass..." << endl;
	for (auto& [asn, as_ptr]: graph)
		as_ptr->policy->process_announcements();
}

bool ASGraph::has_loop(const Announcement& ann, uint32_t asn) {
	for (uint32_t i = ann.start_index; i < ann.end_index; i++) {
		if (arena_as_path[i] == asn)
			return true;
	}
	return false;
}

void ASGraph::propagate_up() {
	for (uint32_t rank = 0; rank < propagation_ranks.size(); rank++) {
		for (AS* node: propagation_ranks[rank]) {
			node->policy->process_announcements();
		}

		// sending to providers
		for (AS* node: propagation_ranks[rank]) {
			for (const auto& [prefix, ann]: node->policy->get_local_rib()) {
				for (AS* provider: node->providers) {
					if (has_loop(ann, provider->asn))
						continue;
					Announcement new_ann;
					if (ann.start_index < ann.end_index && arena_as_path[ann.start_index] == node->asn) {
						new_ann = ann;
						new_ann.received_from_rel = Relationship::CUSTOMER;
						new_ann.next_hop_asn = node->asn;
					} else {
						new_ann = ann.prepend_asn(node->asn, Relationship::CUSTOMER);
					}
					provider->policy->receive(new_ann);
				}
			}
		}
	}
	if (!propagation_ranks.empty()) {
		size_t last_rank = propagation_ranks.size() - 1;
		for (AS* node: propagation_ranks[last_rank])
			node->policy->process_announcements();
	}
}

void ASGraph::propagate_across() {
	for (auto& [asn, as_ptr]: graph) {
		AS* node = as_ptr.get();
		const auto& local_rib = node->policy->get_local_rib();

		for (const auto& [prefix_id, ann]: local_rib) {
			if (ann.received_from_rel == Relationship::CUSTOMER || ann.received_from_rel == Relationship::ORIGIN) {
				for (AS* peer: node->peers) {
					if (has_loop(ann, peer->asn))
						continue;
					Announcement new_ann;
					if (ann.start_index < ann.end_index && arena_as_path[ann.start_index] == node->asn) {
						new_ann = ann;
						new_ann.received_from_rel = Relationship::PEER;
						new_ann.next_hop_asn = node->asn;
					} else {
						new_ann = ann.prepend_asn(node->asn, Relationship::PEER);
					}
					peer->policy->receive(new_ann);
				}
			}
		}
	}
	for (auto& [asn, as_ptr]: graph)
		as_ptr->policy->process_announcements();
}

void ASGraph::propagate_down() {
	for (int rank = propagation_ranks.size() - 1; rank >= 0; rank--) {
		for (AS* node: propagation_ranks[rank]) {
			const auto& local_rib = node->policy->get_local_rib();
			for (const auto& [prefix_id, ann]: local_rib) {
				for (AS* customer: node->customers) {
					if (has_loop(ann, customer->asn))
						continue;
					Announcement new_ann;
					if (ann.start_index < ann.end_index && arena_as_path[ann.start_index] == node->asn) {
						new_ann = ann;
						new_ann.received_from_rel = Relationship::PROVIDER;
						new_ann.next_hop_asn = node->asn;
					} else {
						new_ann = ann.prepend_asn(node->asn, Relationship::PROVIDER);
					}
					customer->policy->receive(new_ann);
				}
			}
		}
		if (rank > 0) {
			for (AS* node: propagation_ranks[rank - 1])
				node->policy->process_announcements();
		}
	}
	if (!propagation_ranks.empty()) {
		for (AS* node: propagation_ranks[0])
			node->policy->process_announcements();
	}
}

void ASGraph::write_to_ribs_csv(const string& filename) {
	std::ofstream file(filename);
	file << "asn,prefix,as_path\n";

	for (const auto& [asn, as_ptr]: graph) {
		for (const auto& [prefix_id, ann]: as_ptr->policy->get_local_rib()) {
			string path_str = "(";
			path_str += std::to_string(asn);

			bool is_origin = (ann.start_index < ann.end_index && arena_as_path[ann.start_index] == asn);
			if (!is_origin) {
				for (uint32_t i = ann.start_index; i < ann.end_index; i++)
					path_str += ", " + std::to_string(arena_as_path[i]);
			}
			// add comma only for origin paths
			if (is_origin)
				path_str += ",";
			path_str += ")";
			file << asn << "," << prefix_id << "," << "\"" << path_str << "\"\n";
		}
	}
}

void ASGraph::parse_rov_asns(const string& path) {
	std::ifstream file(path);
        if (!file)                                                                          throw std::runtime_error("Could not open file");                    string line;

        while (std::getline(file, line)) {
                if (line.empty())
                        continue;
		try {
			uint32_t asn = std::stoul(line);
			AS* as_node = get_or_create_AS(asn);
			as_node->policy = std::make_unique<ROV>();
		} catch (const std::exception& e) {
			std::cerr << "Failed to parse ROV ASN from line: '" << line << "' - " << e.what() << endl;
		}
	}
}
