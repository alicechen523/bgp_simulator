#pragma once
#include "announcement.h"
#include <unordered_map>
#include <vector>

using std::unordered_map, std::string;

class Policy {
protected:
	unordered_map<string, Announcement> local_rib;
	unordered_map<string, vector<Announcement>> received_queue;
public:
	virtual ~Policy() = default;
	static bool is_better(const Announcement& a, const Announcement& b);
	// looks at received queue and chooses best announcement for each prefix, then stores into local_rib
	virtual void process_announcements();
	bool is_covering_prefix(const string& covering, const string& specific);
	void receive(const Announcement& ann);
	const unordered_map<string, Announcement>& get_local_rib() const;
	virtual void seed(const Announcement& ann);
};

class BGP : public Policy {}; // uses Policy behavior

class ROV : public BGP {
public:
	// rejects invalid announcements before comparing and then choose the best announcements out of those 
	void process_announcements() override;
	void seed(const Announcement& ann) override;
};
