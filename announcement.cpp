#include <string>
#include <vector>
#include <cstdint>
#include "announcement.h"
#include <iostream>

using std::string, std::vector;

Announcement::Announcement():
	start_index(0), end_index(0), received_from_rel(Relationship::ORIGIN), next_hop_asn(0), rov_invalid(false) {}

Announcement::Announcement(const string& prefix, uint32_t origin_asn, bool rov_inv):
	prefix_id(prefix), received_from_rel(Relationship::ORIGIN), next_hop_asn(origin_asn), rov_invalid(rov_inv) {
		start_index = arena_as_path.size();
		arena_as_path.push_back(origin_asn);
		end_index = arena_as_path.size();
	}

uint32_t Announcement::get_path_length() const {
	return end_index - start_index;
}

string Announcement::get_path_string() const {
	if (start_index >= end_index)
		return "()";

	string result = "(";
	result += std::to_string(arena_as_path[start_index]);
	for (uint32_t i = start_index + 1; i < end_index; i++)
		result += ", " + std::to_string(arena_as_path[i]);

	result += ",)";
	return result;
}

Announcement Announcement::prepend_asn(uint32_t& asn, Relationship new_rel) const {
	Announcement new_ann;
	new_ann.prefix_id = this->prefix_id;
	new_ann.received_from_rel = new_rel;
	new_ann.next_hop_asn = asn;
	new_ann.rov_invalid = this->rov_invalid;

	// save old path before modifying
	vector<uint32_t> old_path;
	for (uint32_t i = start_index; i < end_index; i++) 
		old_path.push_back(arena_as_path[i]);

	// prepending to arena
	new_ann.start_index = arena_as_path.size();
	arena_as_path.push_back(asn);

	// copying old path to arena
	for (uint32_t val: old_path) {
		arena_as_path.push_back(val);
	}
	new_ann.end_index = arena_as_path.size();
	return new_ann;
}
