CXX = g++
CXXFLAGS = -std=c++17 -Wall -O2

all: bgp_simulator download unzip

bgp_simulator: main.cpp as_graph.cpp policy.cpp announcement.cpp as_graph.h policy.h announcement.h
	$(CXX) $(CXXFLAGS) main.cpp as_graph.cpp policy.cpp announcement.cpp -o $@

download: download_caida.cpp
	$(CXX) $(CXXFLAGS) $< -o $@ -lcurl

unzip: unzip.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

clean:
	rm -f bgp_simulator download unzip

.PHONY: all clean
