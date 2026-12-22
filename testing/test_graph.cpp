#include <iostream>
#include <gtest/gtest.h>
#include "as_graph.h"

TEST(ASGraphTest, CreatingNode) {
	ASGraph graph;
	AS* node = graph.get_or_create_AS(1);
	ASSERT_NE(node, nullptr);
	EXPECT_EQ(node->asn, 1);
	EXPECT_EQ(node->providers.empty(), true);
	EXPECT_EQ(node->customers.empty(), true);
	EXPECT_EQ(node->peers.empty(), true);
	EXPECT_EQ(graph.size(), 1);
}

TEST(ASGraphTest, AddProvidersPeers) {
	ASGraph graph;
	AS* as2 = graph.get_or_create_AS(2);
	AS* as3 = graph.get_or_create_AS(3);
	AS* as4 = graph.get_or_create_AS(4);

	graph.add_relationship(2, 3, -1);
	EXPECT_EQ(as3->providers[0]->asn, 2);
	EXPECT_EQ(as2->customers[0]->asn, 3);
	graph.add_relationship(4, 2, 0);
	EXPECT_EQ(as4->peers[0]->asn, 2);
	EXPECT_EQ(as2->peers[0]->asn, 4);
}

TEST(ASGraphTest, Parsing) {
	ASGraph g;
	EXPECT_NO_THROW(g.parse_data("test_file.cpp"));
	
	AS* as1 = g.get_or_create_AS(1);
	AS* as2 = g.get_or_create_AS(2);
	AS* as3 = g.get_or_create_AS(3);
	AS* as4 = g.get_or_create_AS(4);
	AS* as5 = g.get_or_create_AS(5);

	EXPECT_EQ(as1->customers[0]->asn, 2);
	EXPECT_EQ(as1->customers[1]->asn, 3);
	EXPECT_EQ(as2->providers[0]->asn, 1);
	EXPECT_EQ(as3->providers[0]->asn, 1);

	EXPECT_EQ(as2->customers[0]->asn, 4);
	EXPECT_EQ(as4->providers[0]->asn, 2);

	EXPECT_EQ(as2->customers[1]->asn, 5);
	EXPECT_EQ(as5->providers[0]->asn, 2);

	EXPECT_EQ(as4->peers[0]->asn, 3);
	EXPECT_EQ(as3->peers[0]->asn, 4);

	EXPECT_EQ(as5->customers[0]->asn, 1);
	EXPECT_EQ(as1->providers[0]->asn, 5);
}

TEST(ASGraphTest, Cycles) {
	ASGraph g;
        EXPECT_NO_THROW(g.parse_data("test_file.cpp"));

        AS* as1 = g.get_or_create_AS(1);
        AS* as2 = g.get_or_create_AS(2);
        AS* as3 = g.get_or_create_AS(3);
        AS* as4 = g.get_or_create_AS(4);
        AS* as5 = g.get_or_create_AS(5);

	ASSERT_EQ(g.has_provider_cycle(), true);
	ASSERT_EQ(g.has_customer_cycle(), true);
}
