#include "policy.h"
#include <iostream>

using std::cout, std::endl;

bool Policy::is_better(const Announcement& a, const Announcement& b) {
	if (a.received_from_rel != b.received_from_rel)
		return a.received_from_rel < b.received_from_rel;
	
	if (a.get_path_length() != b.get_path_length())
		return a.get_path_length() < b.get_path_length();

	return a.next_hop_asn < b.next_hop_asn;
}

void Policy::process_announcements() {
	for (auto& [prefix_id, ann_list]: received_queue) {
		if (ann_list.empty())
			continue;

		const Announcement* best = &ann_list[0];
		for (uint32_t i = 1; i < ann_list.size(); i++) {
			if (is_better(ann_list[i], *best)) 
				best = &ann_list[i];
		}

		auto it = local_rib.find(prefix_id);
		if (it == local_rib.end() || is_better(*best, it->second))
			local_rib[prefix_id] = *best;
	}
	received_queue.clear();
}

void Policy::receive(const Announcement& ann) {
	received_queue[ann.prefix_id].push_back(ann);
}

const unordered_map<string, Announcement>& Policy::get_local_rib() const {
	return local_rib;
}

void Policy::seed(const Announcement& ann) {
	local_rib[ann.prefix_id] = ann;
}

void ROV::process_announcements() {
	vector<string> to_remove;
	for (const auto& [prefix_id, ann]: local_rib) {
		if (ann.rov_invalid) 
			to_remove.push_back(prefix_id);
		
	}
	for (const auto& prefix: to_remove)
		local_rib.erase(prefix);

	for (auto& [prefix_id, ann_list]: received_queue) {
		const Announcement* best = nullptr;

		for (const auto& ann: ann_list) {
			if (ann.rov_invalid) 
				continue;
			if (best == nullptr || is_better(ann, *best))
				best = &ann;
		}
		
		// only install if its a valid ann
		if (best != nullptr) {
			auto it = local_rib.find(prefix_id);
			if (it == local_rib.end() || is_better(*best, it->second)) {
				local_rib[prefix_id] = *best;
			} 
		} //else {
		//	auto it = local_rib.find(prefix_id);
		//	if (it != local_rib.end()) 
		//		local_rib.erase(it);
		}
	received_queue.clear();
}

void ROV::seed(const Announcement& ann) {
	if (ann.rov_invalid)
		return; // don't seed invalid ann for ROV ASes
	local_rib[ann.prefix_id] = ann;
}
