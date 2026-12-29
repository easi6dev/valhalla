#include "baldr/graphconstants.h"
#include "baldr/graphreader.h"
#include "gurka.h"

#include <gtest/gtest.h>

using namespace valhalla;

namespace {
const std::string ascii_map = R"(
    A--B--C--D--E
       |
    X--Y
)";
const gurka::ways ways = {
    {"AB", {{"highway", "residential"}}},
    {"BC", {{"highway", "residential"}}},
    {"CD", {{"highway", "residential"}}},
    {"DE", {{"highway", "residential"}}},
    {"XY", {{"highway", "residential"}}},
    {"BY", {{"highway", "footway"}}},
};

gurka::map build(const std::string& name, const std::string& min_nodes) {
  const auto layout = gurka::detail::map_to_coordinates(ascii_map, 100);
  return gurka::buildtiles(layout, ways, {}, {}, "test/data/gurka_small_networks_" + name,
                           {{"mjolnir.data_processing.min_drivable_network_nodes", min_nodes}});
}

const std::string oneway_map = R"(
    A--B--C--D--E

       F  H  J
       G     I
)";
const gurka::ways oneway_ways = {
    {"AB", {{"highway", "residential"}}},
    {"BC", {{"highway", "residential"}}},
    {"CD", {{"highway", "residential"}}},
    {"DE", {{"highway", "residential"}}},
    {"BF", {{"highway", "residential"}, {"oneway", "yes"}}},
    {"FG", {{"highway", "residential"}, {"oneway", "yes"}}},
    {"BH", {{"highway", "residential"}, {"oneway", "yes"}}},
    {"HD", {{"highway", "residential"}, {"oneway", "yes"}}},
    {"IJ", {{"highway", "residential"}, {"oneway", "yes"}}},
    {"JD", {{"highway", "residential"}, {"oneway", "yes"}}},
};

gurka::map build_oneway(const std::string& name) {
  const auto layout = gurka::detail::map_to_coordinates(oneway_map, 100);
  return gurka::buildtiles(layout, oneway_ways, {}, {}, "test/data/gurka_small_networks_" + name,
                           {{"mjolnir.data_processing.min_drivable_network_nodes", "3"}});
}

uint32_t access_of(const gurka::map& map, const std::string& begin, const std::string& end) {
  baldr::GraphReader reader(map.config.get_child("mjolnir"));
  const auto* edge = std::get<1>(gurka::findEdgeByNodes(reader, map.nodes, begin, end));
  return edge->forwardaccess() | edge->reverseaccess();
}
} // namespace

TEST(SmallNetworks, RemovesAutoAndTaxiAccessFromSmallGroup) {
  auto map = build("on", "3");

  EXPECT_FALSE(access_of(map, "X", "Y") & (baldr::kAutoAccess | baldr::kTaxiAccess));
  EXPECT_FALSE(access_of(map, "Y", "X") & (baldr::kAutoAccess | baldr::kTaxiAccess));
}

TEST(SmallNetworks, KeepsOtherAccessOnSmallGroup) {
  auto map = build("other_modes", "3");

  EXPECT_TRUE(access_of(map, "X", "Y") & baldr::kPedestrianAccess);
  EXPECT_TRUE(access_of(map, "X", "Y") & baldr::kMotorcycleAccess);
  auto result = gurka::do_action(valhalla::Options::route, map, {"X", "Y"}, "motorcycle");
  gurka::assert::raw::expect_path(result, {"XY"});
}

TEST(SmallNetworks, KeepsMainRoad) {
  auto map = build("main", "3");

  EXPECT_TRUE(access_of(map, "A", "B") & baldr::kAutoAccess);
  EXPECT_TRUE(access_of(map, "A", "B") & baldr::kTaxiAccess);
  auto result = gurka::do_action(valhalla::Options::route, map, {"A", "E"}, "auto");
  gurka::assert::raw::expect_path(result, {"AB", "BC", "CD", "DE"});
}

TEST(SmallNetworks, PointBesideSmallGroupSnapsToMainRoad) {
  auto map = build("snap", "3");

  for (const std::string costing : {"auto", "taxi"}) {
    auto result = gurka::do_action(valhalla::Options::route, map, {"A", "Y"}, costing);
    gurka::assert::raw::expect_path(result, {"AB"});
  }
}

TEST(SmallNetworks, KeepsGroupAtTheLimit) {
  auto map = build("limit", "2");

  EXPECT_TRUE(access_of(map, "X", "Y") & baldr::kAutoAccess);
}

TEST(SmallNetworks, RemovesEveryGroupUnderTheLimit) {
  auto map = build("all", "6");

  EXPECT_FALSE(access_of(map, "A", "B") & baldr::kAutoAccess);
  EXPECT_FALSE(access_of(map, "X", "Y") & baldr::kAutoAccess);
}

TEST(SmallNetworks, OffByDefault) {
  const auto layout = gurka::detail::map_to_coordinates(ascii_map, 100);
  auto map = gurka::buildtiles(layout, ways, {}, {}, "test/data/gurka_small_networks_default");

  EXPECT_TRUE(access_of(map, "X", "Y") & baldr::kAutoAccess);
}

TEST(SmallNetworks, OffWhenZero) {
  auto map = build("zero", "0");

  EXPECT_TRUE(access_of(map, "X", "Y") & baldr::kAutoAccess);
}

TEST(SmallNetworks, RemovesOneWayDeadEnd) {
  auto map = build_oneway("oneway_dead_end");

  EXPECT_FALSE(access_of(map, "B", "F") & (baldr::kAutoAccess | baldr::kTaxiAccess));
  EXPECT_FALSE(access_of(map, "F", "G") & (baldr::kAutoAccess | baldr::kTaxiAccess));
  EXPECT_TRUE(access_of(map, "B", "F") & baldr::kPedestrianAccess);
}

TEST(SmallNetworks, KeepsOneWayStreetThatRejoins) {
  auto map = build_oneway("oneway_rejoins");

  EXPECT_TRUE(access_of(map, "B", "H") & baldr::kAutoAccess);
  EXPECT_TRUE(access_of(map, "H", "D") & baldr::kAutoAccess);
  auto result = gurka::do_action(valhalla::Options::route, map, {"A", "E"}, "auto");
  gurka::assert::raw::expect_path(result, {"AB", "BC", "CD", "DE"});
}

TEST(SmallNetworks, RemovesOneWayRoadThatCannotBeEntered) {
  auto map = build_oneway("oneway_no_entry");

  EXPECT_FALSE(access_of(map, "I", "J") & (baldr::kAutoAccess | baldr::kTaxiAccess));
  EXPECT_FALSE(access_of(map, "J", "D") & (baldr::kAutoAccess | baldr::kTaxiAccess));
}

TEST(SmallNetworks, PointOnOneWayDeadEndStillGetsRoute) {
  auto map = build_oneway("oneway_snap");

  for (const std::string costing : {"auto", "taxi"}) {
    EXPECT_NO_THROW(gurka::do_action(valhalla::Options::route, map, {"G", "E"}, costing));
    EXPECT_NO_THROW(gurka::do_action(valhalla::Options::route, map, {"A", "I"}, costing));
  }
}

TEST(SmallNetworks, KeepsOtherAccessOnOneWayDeadEnd) {
  auto map = build_oneway("oneway_other_modes");

  EXPECT_TRUE(access_of(map, "F", "G") & baldr::kMotorcycleAccess);
  auto result = gurka::do_action(valhalla::Options::route, map, {"B", "G"}, "motorcycle");
  gurka::assert::raw::expect_path(result, {"BF", "FG"});
}
