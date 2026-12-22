#pragma once
#include <vector>
#include <string>
#include <cstdint>

using std::string, std::vector;

inline vector<uint32_t> arena_as_path;

enum class Relationship : short {
	ORIGIN = 0, CUSTOMER = 1, PEER = 2, PROVIDER = 3
};

class Announcement {
public:
        string prefix_id;
	uint32_t start_index;
        uint32_t end_index;
        Relationship received_from_rel;
        uint32_t next_hop_asn;
        bool rov_invalid;

	uint32_t get_path_length() const;
	string get_path_string() const;
	Announcement prepend_asn(uint32_t& asn, Relationship new_rel) const;

	Announcement();
	Announcement(const string& prefix, uint32_t origin_as, bool rov_inv);

};
