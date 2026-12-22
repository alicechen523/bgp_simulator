# BGP Simulator

A C++ simulator of how BGP route announcements spread between Autonomous Systems (ASes), using CAIDA AS relationship data.

- Builds the AS graph (providers, customers, peers) and rejects provider/customer cycles
- Propagates announcements up, across, then down
- Picks routes by relationship (own, customer, peer, provider), then shortest AS path, then lowest next-hop ASN
- Supports Route Origin Validation (ROV): chosen ASes drop invalid announcements

## Build
Needs g++ (C++17), make, libcurl and bunzip2.

    make

## Run
    ./download   # fetches a recent CAIDA relationship file
    ./bgp_simulator --relationships <as-rel2.txt> --announcements <anns.csv> --rov-asns <rov.csv> --output output.csv

## Compare with expected results
    ./compare_output.sh <expected.csv> <output.csv>
