// SPDX-License-Identifier: AGPL-3.0-or-later
#include "test_framework.h"
#include "../Envy/BTDiscoveryPolicy.h"

static bool test_private_torrent_discovery()
{
	return !BtAllowsPublicDiscovery(true) &&
	       BtSelectSingleTracker(true, false) == BtSingleTracker::Inactive &&
	       BtSelectSingleTracker(true, true) == BtSingleTracker::Announced;
}

static bool test_public_torrent_discovery()
{
	return BtAllowsPublicDiscovery(false) &&
	       BtSelectSingleTracker(false, false) == BtSingleTracker::PublicDefault &&
	       BtSelectSingleTracker(false, true) == BtSingleTracker::Announced;
}

static bool test_announce_length_and_scheme_boundaries()
{
	// Length floor is 10; shorter announce is never usable even with a scheme.
	if (BtAnnounceLooksSupported(9, true) || !BtAnnounceLooksSupported(10, true))
		return false;
	// Unsupported scheme (e.g. https://) fails before dead-tracker checks.
	if (BtAnnounceLooksSupported(40, false))
		return false;
	return BtAnnounceLooksSupported(11, true);
}

static bool test_private_rejected_announce_plan_retains_url()
{
	const BtSingleAnnouncePlan plan = BtPlanSingleAnnounce(true, false);
	return plan.selection == BtSingleTracker::Inactive &&
	       plan.mode == BtTrackerModeIntent::Inactive &&
	       plan.retainRejectedAnnounce &&
	       !plan.usePublicDefault;
}

static bool test_public_rejected_announce_plan_uses_default()
{
	const BtSingleAnnouncePlan plan = BtPlanSingleAnnounce(false, false);
	return plan.selection == BtSingleTracker::PublicDefault &&
	       plan.mode == BtTrackerModeIntent::Single &&
	       !plan.retainRejectedAnnounce &&
	       plan.usePublicDefault;
}

static bool test_usable_announce_plan_keeps_announced()
{
	const BtSingleAnnouncePlan privateOk = BtPlanSingleAnnounce(true, true);
	const BtSingleAnnouncePlan publicOk = BtPlanSingleAnnounce(false, true);
	return privateOk.selection == BtSingleTracker::Announced &&
	       privateOk.mode == BtTrackerModeIntent::Single &&
	       !privateOk.retainRejectedAnnounce &&
	       !privateOk.usePublicDefault &&
	       publicOk.selection == BtSingleTracker::Announced &&
	       publicOk.mode == BtTrackerModeIntent::Single &&
	       !publicOk.retainRejectedAnnounce &&
	       !publicOk.usePublicDefault;
}

static bool test_boundary_announce_feeds_plan()
{
	// Parser wiring: length/scheme gate → usable flag → plan.
	const bool shortHttps = BtAnnounceLooksSupported(9, true);
	const bool okHttp = BtAnnounceLooksSupported(10, true);
	const BtSingleAnnouncePlan privateShort = BtPlanSingleAnnounce(true, shortHttps);
	const BtSingleAnnouncePlan publicShort = BtPlanSingleAnnounce(false, shortHttps);
	const BtSingleAnnouncePlan privateOk = BtPlanSingleAnnounce(true, okHttp);
	return privateShort.retainRejectedAnnounce &&
	       publicShort.usePublicDefault &&
	       privateOk.selection == BtSingleTracker::Announced;
}

void register_bt_discovery_policy_tests(TestSuite& suite)
{
	suite.add_test("bt_discovery_private_blocks_public_paths", test_private_torrent_discovery);
	suite.add_test("bt_discovery_public_preserves_discovery_and_fallback", test_public_torrent_discovery);
	suite.add_test("bt_discovery_announce_length_scheme_boundaries", test_announce_length_and_scheme_boundaries);
	suite.add_test("bt_discovery_private_rejected_retains_inactive", test_private_rejected_announce_plan_retains_url);
	suite.add_test("bt_discovery_public_rejected_uses_default", test_public_rejected_announce_plan_uses_default);
	suite.add_test("bt_discovery_usable_announce_keeps_announced", test_usable_announce_plan_keeps_announced);
	suite.add_test("bt_discovery_boundary_feeds_single_announce_plan", test_boundary_announce_feeds_plan);
}

ENVY_REGISTER_TEST_MODULE(register_bt_discovery_policy_tests);
