//
// test_kad_udp_firewall_tester_smoke.cpp
//
// Deterministic tests for the Kad2 UDP firewall tester (#515).
// Pure helpers only — no CKademlia, no live network, no Sleep().
// Oracle: emulebb/emulebb @ e854150 and amule-org/amule @ 87baca4, srchybrid|src
// opcodes.h / KademliaUDPListener.cpp / UDPFirewallTester.cpp / BaseClient.cpp /
// ClientList.cpp (see KadUdpFirewallTester.h).
//
// This file is part of Envy (getenvy.com) (C) 2016-2026
//

#include "test_framework.h"
#include "../Envy/KadUdpFirewallTester.h"

#include <cstring>
#include <vector>

static const DWORD kPeerA = 0x08080808u; // 8.8.8.8
static const DWORD kPeerB = 0x09090909u; // 9.9.9.9
static const DWORD kPeerC = 0x04040404u; // 4.4.4.4
static const WORD kUdp = 4672;

// ---- 0x62 KADEMLIA2_FIREWALLUDP framing ----

static bool test_udpfw_result_exact_3()
{
	// <errorcode 1=0><port 4672 LE>
	const BYTE golden[] = { 0x00, 0x40, 0x12 };
	KadUdpFwResultPacket res;
	return KadParseFirewallUdpResult(golden, 3, res) == KadUdpFwParseStatus::Ok && res.errorCode == 0 && res.incomingPort == kUdp;
}

static bool test_udpfw_result_truncated()
{
	const BYTE buf[2] = { 0x00, 0x40 };
	KadUdpFwResultPacket res;
	return KadParseFirewallUdpResult(buf, 2, res) == KadUdpFwParseStatus::WrongSize && KadParseFirewallUdpResult(nullptr, 3, res) == KadUdpFwParseStatus::WrongSize;
}

static bool test_udpfw_result_trailing_tolerated()
{
	// eMule peeks the fields after a < 3 check; trailing bytes are ignored.
	const BYTE buf[5] = { 0x01, 0x40, 0x12, 0xAA, 0xBB };
	KadUdpFwResultPacket res;
	return KadParseFirewallUdpResult(buf, 5, res) == KadUdpFwParseStatus::Ok && res.errorCode == 1 && res.incomingPort == kUdp;
}

static bool test_udpfw_probe_build_golden()
{
	BYTE out[3] = {};
	KadBuildFirewallUdpProbe(out, KAD_UDPFW_ERROR_OK, 4662); // 4662 = 0x1236 -> 36 12
	return out[0] == 0x00 && out[1] == 0x36 && out[2] == 0x12;
}

static bool test_udpfw_probe_build_biased()
{
	BYTE out[3] = {};
	KadBuildFirewallUdpProbe(out, KAD_UDPFW_ERROR_BIASED, 0xFFFF);
	return out[0] == 0x01 && out[1] == 0xFF && out[2] == 0xFF;
}

// ---- 0xA7 OP_FWCHECKUDPREQ framing ----

static bool test_udpfw_req_exact_8()
{
	// <intern 4672><extern 0><key 0xAABBCCDD> per eMule SendFirewallCheckUDPRequest.
	BYTE buf[8];
	KadBuildUdpFwCheckRequest(buf, kUdp, 0, 0xAABBCCDDu);
	const BYTE golden[] = { 0x40, 0x12, 0x00, 0x00, 0xDD, 0xCC, 0xBB, 0xAA };
	return memcmp(buf, golden, 8) == 0;
}

static bool test_udpfw_req_parse_roundtrip()
{
	BYTE buf[8];
	KadBuildUdpFwCheckRequest(buf, 1234, 5678, 0x01020304u);
	KadUdpFwCheckRequest req;
	return KadParseUdpFwCheckRequest(buf, 8, req) == KadUdpFwParseStatus::Ok && req.internPort == 1234 && req.externPort == 5678 && req.senderKey == 0x01020304u;
}

static bool test_udpfw_req_truncated()
{
	BYTE buf[8] = {};
	KadUdpFwCheckRequest req;
	return KadParseUdpFwCheckRequest(buf, 7, req) == KadUdpFwParseStatus::WrongSize && KadParseUdpFwCheckRequest(nullptr, 8, req) == KadUdpFwParseStatus::WrongSize;
}

static bool test_udpfw_req_trailing_tolerated()
{
	BYTE buf[10] = {};
	KadUdpFwCheckRequest req;
	return KadParseUdpFwCheckRequest(buf, 10, req) == KadUdpFwParseStatus::Ok;
}

// ---- Port rule + probe plan ----

static bool test_udpfw_port_rule()
{
	return KadUdpFwIncomingPortExpected(kUdp, kUdp, 0) && !KadUdpFwIncomingPortExpected(0, kUdp, 0) && !KadUdpFwIncomingPortExpected(1234, kUdp, 0) && KadUdpFwIncomingPortExpected(9999, kUdp, 9999) && !KadUdpFwIncomingPortExpected(0, 0, 0);
}

static bool test_udpfw_plan_intern_only()
{
	const KadUdpFwProbePlan plan = KadPlanFirewallUdpProbes(kUdp, 0, false);
	return plan.count == 1 && plan.errorCode[0] == KAD_UDPFW_ERROR_OK && plan.targetPort[0] == kUdp;
}

static bool test_udpfw_plan_intern_and_extern()
{
	const KadUdpFwProbePlan plan = KadPlanFirewallUdpProbes(kUdp, 4673, false);
	return plan.count == 2 && plan.targetPort[0] == kUdp && plan.targetPort[1] == 4673 && plan.errorCode[0] == KAD_UDPFW_ERROR_OK && plan.errorCode[1] == KAD_UDPFW_ERROR_OK;
}

static bool test_udpfw_plan_same_port_single()
{
	const KadUdpFwProbePlan plan = KadPlanFirewallUdpProbes(kUdp, kUdp, false);
	return plan.count == 1;
}

static bool test_udpfw_plan_biased_marks_both()
{
	const KadUdpFwProbePlan plan = KadPlanFirewallUdpProbes(kUdp, 4673, true);
	return plan.count == 2 && plan.errorCode[0] == KAD_UDPFW_ERROR_BIASED && plan.errorCode[1] == KAD_UDPFW_ERROR_BIASED;
}

static bool test_udpfw_plan_zero_intern_aborts()
{
	const KadUdpFwProbePlan plan = KadPlanFirewallUdpProbes(0, 4673, false);
	return plan.count == 0;
}

// ---- Candidate eligibility (eMule QueryNextClient rules) ----

static bool test_udpfw_candidate_rules()
{
	const BYTE v6 = KAD_UDPFW_MIN_VERSION;
	return KadUdpFwCandidateEligible(v6, kUdp, kPeerA, 0, false, false) && !KadUdpFwCandidateEligible(5, kUdp, kPeerA, 0, false, false) && !KadUdpFwCandidateEligible(0, kUdp, kPeerA, 0, false, false) && !KadUdpFwCandidateEligible(v6, 0, kPeerA, 0, false, false) && !KadUdpFwCandidateEligible(v6, kUdp, 0x7F000001u, 0, false, false) // loopback
	       && !KadUdpFwCandidateEligible(v6, kUdp, 0xFFFFFFFFu, 0, false, false)                                                                                                                                                                                                                                                            // broadcast
	       && !KadUdpFwCandidateEligible(v6, kUdp, kPeerA, kPeerA, false, false)                                                                                                                                                                                                                                                            // self
	       && !KadUdpFwCandidateEligible(v6, kUdp, kPeerA, 0, true, false)                                                                                                                                                                                                                                                                  // in routing zone
	       && !KadUdpFwCandidateEligible(v6, kUdp, kPeerA, 0, false, true);                                                                                                                                                                                                                                                                 // already asked
}

// ---- State machine ----

static KadUdpFirewallTester make_running(DWORD now)
{
	KadUdpFirewallTester t;
	t.OnKadStart(now);
	t.ReCheck(now + 1, false);
	t.BeginProbeRequest(kPeerA, now + 2);
	t.BeginProbeRequest(kPeerB, now + 3);
	return t;
}

static bool test_udpfw_initial_unknown()
{
	KadUdpFirewallTester t;
	t.OnKadStart(1000);
	// A fresh tester owes a round: two probe requests may be registered as
	// soon as the Kad network is joined.
	return t.State() == KadUdpFirewallState::Unknown && !t.IsVerified() && t.IsRunning() && t.UsedCount() == 0 && t.NeedsProbeRequests();
}

static bool test_udpfw_begin_starts_testing()
{
	KadUdpFirewallTester t;
	t.OnKadStart(1000);
	t.ReCheck(1000, false);
	if (!t.BeginProbeRequest(kPeerA, 1010))
		return false;
	if (t.State() != KadUdpFirewallState::Testing)
		return false;
	if (t.RunningCount() != 1 || t.FinishedCount() != 0)
		return false;
	// Second client accepted, third refused (eMule asks exactly two).
	if (!t.BeginProbeRequest(kPeerB, 1020))
		return false;
	return !t.NeedsProbeRequests() && !t.BeginProbeRequest(kPeerC, 1030);
}

static bool test_udpfw_success_is_open_verified()
{
	KadUdpFirewallTester t = make_running(1000);
	if (t.OnProbeResult(kPeerA, true, false, 1100) != KadUdpFwResultStatus::Succeeded)
		return false;
	if (t.State() != KadUdpFirewallState::Open || !t.IsVerified())
		return false;
	if (t.IsRunning() || t.NeedsProbeRequests())
		return false;
	// Late second answer only consumes the slot (eMule: "its all over already").
	return t.OnProbeResult(kPeerB, true, false, 1200) == KadUdpFwResultStatus::NotRunning && t.State() == KadUdpFirewallState::Open;
}

static bool test_udpfw_two_failures_firewalled_verified()
{
	KadUdpFirewallTester t = make_running(1000);
	if (t.OnProbeResult(kPeerA, false, false, 1100) != KadUdpFwResultStatus::Accepted)
		return false;
	if (t.State() != KadUdpFirewallState::Testing || !t.IsRunning())
		return false;
	if (t.OnProbeResult(kPeerB, false, false, 1200) != KadUdpFwResultStatus::Failed)
		return false;
	return t.State() == KadUdpFirewallState::Firewalled && t.IsVerified() && !t.IsRunning();
}

static bool test_udpfw_cancelled_does_not_finish()
{
	KadUdpFirewallTester t;
	t.OnKadStart(1000);
	t.ReCheck(1000, false);
	t.BeginProbeRequest(kPeerA, 1010);
	// Biased helper result (errorcode 1 on expected port): cancelled.
	if (t.OnProbeResult(kPeerA, false, true, 1100) != KadUdpFwResultStatus::Cancelled)
		return false;
	if (t.FinishedCount() != 0 || !t.IsRunning() || !t.NeedsProbeRequests())
		return false;
	// A cancelled slot is not re-asked within the round.
	return t.AlreadyRequested(kPeerA) && t.BeginProbeRequest(kPeerB, 1200);
}

static bool test_udpfw_cancel_on_send_failure_frees_slot()
{
	KadUdpFirewallTester t;
	t.OnKadStart(1000);
	t.ReCheck(1000, false);
	t.BeginProbeRequest(kPeerA, 1010);
	t.CancelProbeRequest(kPeerA);
	if (t.RunningCount() != 0 || t.AlreadyRequested(kPeerA))
		return false;
	// Unknown IP cancel is a no-op; the round stays in flight (Testing).
	t.CancelProbeRequest(kPeerC);
	return t.RunningCount() == 0 && t.State() == KadUdpFirewallState::Testing;
}

static bool test_udpfw_unrequested_result_ignored()
{
	KadUdpFirewallTester t;
	t.OnKadStart(1000);
	return t.OnProbeResult(kPeerA, true, false, 1000) == KadUdpFwResultStatus::Unrequested && t.State() == KadUdpFirewallState::Unknown;
}

static bool test_udpfw_duplicate_result_ignored()
{
	KadUdpFirewallTester t = make_running(1000);
	if (t.OnProbeResult(kPeerA, false, false, 1100) != KadUdpFwResultStatus::Accepted)
		return false;
	return t.OnProbeResult(kPeerA, true, false, 1200) == KadUdpFwResultStatus::Duplicate && t.FinishedCount() == 1;
}

static bool test_udpfw_client_closed_counts_failure()
{
	KadUdpFirewallTester t = make_running(1000);
	if (t.OnProbeClientClosed(kPeerA, t.Round(), 1100) != KadUdpFwResultStatus::Accepted)
		return false;
	// The remaining client answers success: round still opens.
	if (t.OnProbeResult(kPeerB, true, false, 1200) != KadUdpFwResultStatus::Succeeded)
		return false;
	return t.State() == KadUdpFirewallState::Open && t.IsVerified();
}

static bool test_udpfw_timeout_needs_tcp_firewalled()
{
	KadUdpFirewallTester t = make_running(1000); // testStart ~1001
	t.OnTimer(1001 + KAD_UDPFW_TEST_TIMEOUT_MS + 1, false);
	if (t.IsFirewalledUdp(false) || t.IsFirewalledUdp(true))
		return false; // TCP open: no firewalled verdict from the timeout
	t.OnTimer(1001 + KAD_UDPFW_TEST_TIMEOUT_MS + 2, true);
	// The timeout verdict is published as Firewalled (eMule's IsFirewalledUDP
	// reports firewalled from that moment) while verification stays false.
	return t.IsFirewalledUdp(true) && t.IsFirewalledUdp(false) && !t.IsVerified() && t.State() == KadUdpFirewallState::Firewalled;
}

static bool test_udpfw_timeout_cleared_by_verdict()
{
	KadUdpFirewallTester t = make_running(1000);
	t.OnTimer(1001 + KAD_UDPFW_TEST_TIMEOUT_MS + 1, true);
	if (!t.IsFirewalledUdp(true))
		return false;
	if (t.OnProbeResult(kPeerA, true, false, 1001 + KAD_UDPFW_TEST_TIMEOUT_MS + 2) != KadUdpFwResultStatus::Succeeded)
		return false;
	return t.State() == KadUdpFirewallState::Open && t.IsVerified() && t.OnProbeResult(kPeerB, true, false, 1300) == KadUdpFwResultStatus::NotRunning;
}

static bool test_udpfw_last_state_during_retest()
{
	KadUdpFirewallTester t = make_running(1000);
	if (t.OnProbeResult(kPeerA, false, false, 1100) != KadUdpFwResultStatus::Accepted)
		return false;
	if (t.OnProbeResult(kPeerB, false, false, 1200) != KadUdpFwResultStatus::Failed)
		return false;
	// Confirmed firewalled re-tests after the recheck cadence.
	t.OnTimer(1200 + KAD_UDPFW_RECHECK_MS + 1, true);
	if (t.State() != KadUdpFirewallState::Testing || !t.IsVerified())
		return false;
	if (!t.NeedsProbeRequests())
		return false;
	// While the fresh round runs, the last confirmed state is reported.
	return t.IsFirewalledUdp(true) && !t.IsFirewalledUdp(false);
}

static bool test_udpfw_recheck_invalidates_outstanding_probes()
{
	KadUdpFirewallTester t = make_running(1000);
	t.OnProbeResult(kPeerA, false, false, 1100);
	t.OnProbeResult(kPeerB, false, false, 1200);
	t.OnTimer(1200 + KAD_UDPFW_RECHECK_MS + 1, true);
	// A fresh round invalidates the previous round's outstanding probes so
	// their late results or disconnects can neither vote nor finish it.
	if (t.UsedCount() != 0)
		return false;
	if (!t.NeedsProbeRequests() || t.RunningCount() != 0)
		return false;
	if (t.OnProbeResult(kPeerA, true, false, 1300) != KadUdpFwResultStatus::Unrequested)
		return false;
	// The verified flag survives a recheck (eMule keeps m_bIsFWVerifiedUDP);
	// only Reset (kad stop / port change) drops it.
	return t.IsVerified() && t.State() == KadUdpFirewallState::Testing;
}

static bool test_udpfw_round_bumps_on_fresh_rounds()
{
	KadUdpFirewallTester t;
	const DWORD start = t.Round();
	t.ReCheck(1000, false);
	if (t.Round() == start)
		return false;
	const DWORD afterRecheck = t.Round();
	t.OnKadStart(2000); // Reset() path (kad stop/start, port change)
	return t.Round() != afterRecheck && !t.IsVerified() && t.UsedCount() == 0;
}

static bool test_udpfw_used_history_bounded_and_rotates()
{
	KadUdpFirewallTester t;
	t.OnKadStart(1000);
	t.ReCheck(1000, false);
	// Keep the round open by cancelling every result so needs stay true.
	for (size_t i = 0; i < KAD_UDPFW_MAX_USED_CLIENTS + 4; ++i)
	{
		const DWORD ip = 0x0A000000u + static_cast<DWORD>(i);
		if (!t.BeginProbeRequest(ip, 1000 + static_cast<DWORD>(i)))
			return false;
		t.OnProbeResult(ip, false, true, 1000 + static_cast<DWORD>(i)); // cancelled
	}
	return t.UsedCount() == KAD_UDPFW_MAX_USED_CLIENTS && t.IsRunning() && t.NeedsProbeRequests() && t.State() == KadUdpFirewallState::Testing;
}

static bool test_udpfw_stop_resets_everything()
{
	KadUdpFirewallTester t = make_running(1000);
	t.OnProbeResult(kPeerA, false, false, 1100);
	t.OnKadStop();
	return t.State() == KadUdpFirewallState::Unknown && !t.IsVerified() && t.UsedCount() == 0 && t.RunningCount() == 0 && t.FinishedCount() == 0 && t.TestStart() == 0;
}

static bool test_udpfw_tcp_state_independent()
{
	// A UDP verdict never implies anything about the TCP state holder
	// (separate classes here; the shared enum only mirrors value names).
	KadUdpFirewallTester udp;
	udp.OnKadStart(1);
	udp.ReCheck(1, false);
	udp.BeginProbeRequest(kPeerA, 10);
	udp.BeginProbeRequest(kPeerB, 11);
	udp.OnProbeResult(kPeerA, true, false, 20);
	KadFirewallCheck tcp;
	tcp.OnKadStart(1, 4662);
	return udp.State() == KadUdpFirewallState::Open && tcp.TcpState() == KadTcpFirewallState::Unknown && static_cast<BYTE>(KadUdpFirewallState::Open) == static_cast<BYTE>(KadTcpFirewallState::Open) && static_cast<BYTE>(KadUdpFirewallState::Firewalled) == static_cast<BYTE>(KadTcpFirewallState::Firewalled);
}

static bool test_udpfw_result_status_values_distinct()
{
	return KadUdpFwResultStatus::Accepted != KadUdpFwResultStatus::Unrequested && KadUdpFwResultStatus::Unrequested != KadUdpFwResultStatus::Duplicate && KadUdpFwResultStatus::Duplicate != KadUdpFwResultStatus::NotRunning && KadUdpFwResultStatus::NotRunning != KadUdpFwResultStatus::Cancelled && KadUdpFwResultStatus::Cancelled != KadUdpFwResultStatus::Failed && KadUdpFwResultStatus::Failed != KadUdpFwResultStatus::Succeeded;
}

// ---- NODEFWCHECKUDP lookup and candidate acquisition (eMuleBB UDPFirewallTester.cpp) ----

static const BYTE kOwnId[16] = { 0xA0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };

static KadUdpFwPossible make_possible(DWORD ip, BYTE version = 8, WORD tcp = 4662, BYTE idByte = 0x11)
{
	KadUdpFwPossible c;
	memset(c.id, idByte, sizeof(c.id));
	c.ipHost = ip;
	c.udpPort = kUdp;
	c.tcpPort = tcp;
	c.version = version;
	return c;
}

static bool test_udpfw_search_is_wanted_once_per_round()
{
	KadUdpFirewallTester t;
	t.OnKadStart(1000);
	if (!t.WantsNodeSearch(1000))
		return false; // eMule Connected(): start the lookup as soon as Kad is up
	t.NoteNodeSearchStarted(1000);
	// The timeout clock now runs even though no probe request exists yet
	// (eMule sets m_dwTestStart together with FindNodeFWCheckUDP).
	if (t.TestStart() != 1000 || t.State() != KadUdpFirewallState::Testing)
		return false;
	if (t.WantsNodeSearch(1000 + KAD_UDPFW_SEARCH_RETRY_MS - 1))
		return false;
	// ReCheck owes a new lookup (eMule ReCheckFirewallUDP).
	t.ReCheck(5000, false);
	return t.WantsNodeSearch(5000);
}

static bool test_udpfw_search_retry_only_without_candidates()
{
	KadUdpFirewallTester t;
	t.OnKadStart(1000);
	t.NoteNodeSearchStarted(1000);
	if (!t.WantsNodeSearch(1000 + KAD_UDPFW_SEARCH_RETRY_MS))
		return false; // nothing came back: ask again
	t.NoteNodeSearchStarted(1000 + KAD_UDPFW_SEARCH_RETRY_MS);
	// The retry must not move the timeout clock.
	if (t.TestStart() != 1000)
		return false;
	// A pending candidate means the answers are still being worked off.
	t.AddPossible(make_possible(kPeerA));
	if (t.WantsNodeSearch(1000 + 3 * KAD_UDPFW_SEARCH_RETRY_MS))
		return false;
	// An in-flight probe also blocks another lookup (search budget).
	KadUdpFirewallTester inflight;
	inflight.OnKadStart(2000);
	inflight.NoteNodeSearchStarted(2000);
	if (!inflight.BeginProbeRequest(kPeerA, 2010))
		return false;
	if (inflight.WantsNodeSearch(2000 + KAD_UDPFW_SEARCH_RETRY_MS))
		return false;
	inflight.CancelProbeRequest(kPeerA);
	if (!inflight.WantsNodeSearch(2000 + KAD_UDPFW_SEARCH_RETRY_MS))
		return false;
	// Bounded: three lookups per round.
	KadUdpFirewallTester u;
	u.OnKadStart(0);
	for (unsigned i = 0; i < KAD_UDPFW_MAX_SEARCHES_PER_ROUND; ++i)
	{
		if (!u.WantsNodeSearch(i * KAD_UDPFW_SEARCH_RETRY_MS))
			return false;
		u.NoteNodeSearchStarted(i * KAD_UDPFW_SEARCH_RETRY_MS);
	}
	return !u.WantsNodeSearch(10 * KAD_UDPFW_SEARCH_RETRY_MS);
}

static bool test_udpfw_stale_close_wrong_round_ignored()
{
	KadUdpFirewallTester t;
	t.OnKadStart(1000);
	const DWORD round1 = t.Round();
	if (!t.BeginProbeRequest(kPeerA, 1010))
		return false;
	t.ReCheck(2000, false);
	if (!t.BeginProbeRequest(kPeerA, 2010))
		return false;
	// Late close from the previous round must not finish the fresh probe.
	if (t.OnProbeClientClosed(kPeerA, round1, 2020) != KadUdpFwResultStatus::Unrequested)
		return false;
	return t.RunningCount() == 1 && t.FinishedCount() == 0;
}

static bool test_udpfw_search_stops_when_round_finished()
{
	KadUdpFirewallTester t;
	t.OnKadStart(1000);
	t.NoteNodeSearchStarted(1000);
	t.AddPossible(make_possible(kPeerA));
	t.AddPossible(make_possible(kPeerB));
	if (!t.QueryNextClient(1010, 0, kOwnId, [](DWORD)
	                       { return false; }, [](const KadUdpFwPossible&)
	                       { return true; }))
		return false;
	if (t.OnProbeResult(kPeerB, true, false, 1020) != KadUdpFwResultStatus::Succeeded)
		return false;
	// Open verdict: no more lookups, no more candidates (eMule clears the
	// possible list and cancels the search, the used list stays).
	return !t.WantsNodeSearch(1000 + 10 * KAD_UDPFW_SEARCH_RETRY_MS) && t.PossibleCount() == 0 && !t.AddPossible(make_possible(kPeerC)) && !t.NodeSearchActive(1030);
}

static bool test_udpfw_search_lifetime()
{
	KadUdpFirewallTester t;
	t.OnKadStart(1000);
	if (t.NodeSearchActive(1000))
		return false;
	t.NoteNodeSearchStarted(1000);
	return t.NodeSearchActive(1000 + KAD_UDPFW_SEARCH_LIFETIME_MS - 1) && !t.NodeSearchActive(1000 + KAD_UDPFW_SEARCH_LIFETIME_MS);
}

static bool test_udpfw_possible_newest_first_bounded_deduped()
{
	KadUdpFirewallTester t;
	t.OnKadStart(0);
	if (!t.AddPossible(make_possible(kPeerA)) || !t.AddPossible(make_possible(kPeerB)))
		return false;
	if (t.AddPossible(make_possible(kPeerA)))
		return false; // same IP twice
	if (t.AddPossible(make_possible(0)))
		return false;
	// Newest first: B is taken before A (eMule AddHead + RemoveHead).
	DWORD first = 0;
	t.QueryNextClient(10, 0, kOwnId, [](DWORD)
	                  { return false; }, [&](const KadUdpFwPossible& c)
	                  {
		first = c.ipHost;
		return true; });
	if (first != kPeerB)
		return false;
	// Bounded: the oldest falls off once the list is full.
	KadUdpFirewallTester u;
	u.OnKadStart(0);
	for (DWORD i = 0; i < KAD_UDPFW_MAX_POSSIBLE + 5; ++i)
		u.AddPossible(make_possible(0x0A000000u + i + 1));
	return u.PossibleCount() == KAD_UDPFW_MAX_POSSIBLE;
}

static bool test_udpfw_query_next_applies_emule_rules()
{
	KadUdpFirewallTester t;
	t.OnKadStart(0);
	const DWORD ownIp = 0x0B0B0B0Bu;
	// Newest first, so add the winner last... it must be reached after every rejected one.
	t.AddPossible(make_possible(kPeerC));    // the one that passes
	t.AddPossible(make_possible(kPeerA, 5)); // Kad version 5: no UDP firewall check
	t.AddPossible(make_possible(ownIp));     // ourselves by IP
	KadUdpFwPossible self = make_possible(0x0C0C0C0Cu);
	memcpy(self.id, kOwnId, 16);
	t.AddPossible(self);                             // ourselves by Kad ID
	t.AddPossible(make_possible(0x0D0D0D0Du, 8, 0)); // no TCP port to dial
	t.AddPossible(make_possible(0x0E0E0E0Eu));       // already in the routing zone
	std::vector<DWORD> dialed;
	const bool ok = t.QueryNextClient(
	    100, ownIp, kOwnId, [](DWORD ip)
	    { return ip == 0x0E0E0E0Eu; }, [&](const KadUdpFwPossible& c)
	    {
		    dialed.push_back(c.ipHost);
		    return true; });
	return ok && dialed.size() == 1 && dialed[0] == kPeerC && t.RunningCount() == 1 && t.AlreadyRequested(kPeerC) && t.PossibleCount() == 0;
}

static bool test_udpfw_query_next_dial_failure_frees_slot_and_tries_next()
{
	KadUdpFirewallTester t;
	t.OnKadStart(0);
	t.AddPossible(make_possible(kPeerB));
	t.AddPossible(make_possible(kPeerA)); // taken first, its client cannot be made
	const bool ok = t.QueryNextClient(
	    100, 0, kOwnId, [](DWORD)
	    { return false; }, [](const KadUdpFwPossible& c)
	    { return c.ipHost != kPeerA; });
	// A failed dial is not a used client (eMule DoRequestFirewallCheckUDP false):
	// no slot, no running count, and the IP may be offered again later.
	return ok && t.RunningCount() == 1 && !t.AlreadyRequested(kPeerA) && t.AlreadyRequested(kPeerB);
}

static bool test_udpfw_query_next_never_exceeds_clients_to_ask()
{
	KadUdpFirewallTester t;
	t.OnKadStart(0);
	t.AddPossible(make_possible(kPeerA));
	t.AddPossible(make_possible(kPeerB));
	t.AddPossible(make_possible(kPeerC));
	unsigned dials = 0;
	auto none = [](DWORD)
	{ return false; };
	auto dial = [&](const KadUdpFwPossible&)
	{
		++dials;
		return true;
	};
	while (t.QueryNextClient(100, 0, kOwnId, none, dial))
	{
	}
	if (dials != KAD_UDPFW_CLIENTS_TO_ASK || t.NeedsProbeRequests())
		return false;
	// A cancelled test frees its slot and the next waiting candidate is used.
	t.CancelProbeRequest(kPeerC);
	t.AddPossible(make_possible(0x0F0F0F0Fu));
	return t.QueryNextClient(200, 0, kOwnId, none, dial) && dials == 3;
}

static bool test_udpfw_query_next_skips_ips_of_earlier_rounds_only_within_round()
{
	KadUdpFirewallTester t;
	t.OnKadStart(0);
	t.AddPossible(make_possible(kPeerA));
	auto none = [](DWORD)
	{ return false; };
	auto yes = [](const KadUdpFwPossible&)
	{ return true; };
	if (!t.QueryNextClient(10, 0, kOwnId, none, yes))
		return false;
	// Same IP again in the same round: refused (never ask an IP twice).
	t.AddPossible(make_possible(kPeerA));
	if (t.QueryNextClient(20, 0, kOwnId, none, yes))
		return false;
	// ReCheck clears the history, so the next round may use it again.
	t.ReCheck(30, false);
	t.AddPossible(make_possible(kPeerA));
	return t.QueryNextClient(40, 0, kOwnId, none, yes);
}

static bool test_udpfw_timeout_runs_from_search_start_without_any_probe()
{
	// No candidate ever turned up: eMule still reports firewalled (unverified)
	// six minutes after the lookup started when TCP is firewalled.
	KadUdpFirewallTester t;
	t.OnKadStart(1000);
	t.NoteNodeSearchStarted(1000);
	t.OnTimer(1000 + KAD_UDPFW_TEST_TIMEOUT_MS - 1, true);
	if (t.IsFirewalledUdp(false))
		return false;
	t.OnTimer(1000 + KAD_UDPFW_TEST_TIMEOUT_MS, true);
	return t.IsFirewalledUdp(false) && !t.IsVerified();
}

void register_kad_udp_firewall_tester_smoke_tests(TestSuite& suite)
{
	suite.add_test("kad_udpfw_result_exact_3", test_udpfw_result_exact_3);
	suite.add_test("kad_udpfw_result_truncated", test_udpfw_result_truncated);
	suite.add_test("kad_udpfw_result_trailing", test_udpfw_result_trailing_tolerated);
	suite.add_test("kad_udpfw_probe_build", test_udpfw_probe_build_golden);
	suite.add_test("kad_udpfw_probe_build_biased", test_udpfw_probe_build_biased);
	suite.add_test("kad_udpfw_req_build", test_udpfw_req_exact_8);
	suite.add_test("kad_udpfw_req_roundtrip", test_udpfw_req_parse_roundtrip);
	suite.add_test("kad_udpfw_req_truncated", test_udpfw_req_truncated);
	suite.add_test("kad_udpfw_req_trailing", test_udpfw_req_trailing_tolerated);
	suite.add_test("kad_udpfw_port_rule", test_udpfw_port_rule);
	suite.add_test("kad_udpfw_plan_intern_only", test_udpfw_plan_intern_only);
	suite.add_test("kad_udpfw_plan_intern_extern", test_udpfw_plan_intern_and_extern);
	suite.add_test("kad_udpfw_plan_same_port", test_udpfw_plan_same_port_single);
	suite.add_test("kad_udpfw_plan_biased", test_udpfw_plan_biased_marks_both);
	suite.add_test("kad_udpfw_plan_zero_intern", test_udpfw_plan_zero_intern_aborts);
	suite.add_test("kad_udpfw_candidate_rules", test_udpfw_candidate_rules);
	suite.add_test("kad_udpfw_initial_unknown", test_udpfw_initial_unknown);
	suite.add_test("kad_udpfw_begin_testing", test_udpfw_begin_starts_testing);
	suite.add_test("kad_udpfw_success_open", test_udpfw_success_is_open_verified);
	suite.add_test("kad_udpfw_two_failures", test_udpfw_two_failures_firewalled_verified);
	suite.add_test("kad_udpfw_cancelled_no_finish", test_udpfw_cancelled_does_not_finish);
	suite.add_test("kad_udpfw_cancel_frees_slot", test_udpfw_cancel_on_send_failure_frees_slot);
	suite.add_test("kad_udpfw_unrequested", test_udpfw_unrequested_result_ignored);
	suite.add_test("kad_udpfw_duplicate", test_udpfw_duplicate_result_ignored);
	suite.add_test("kad_udpfw_closed_counts_failure", test_udpfw_client_closed_counts_failure);
	suite.add_test("kad_udpfw_timeout_tcp_gate", test_udpfw_timeout_needs_tcp_firewalled);
	suite.add_test("kad_udpfw_timeout_cleared", test_udpfw_timeout_cleared_by_verdict);
	suite.add_test("kad_udpfw_last_state_retest", test_udpfw_last_state_during_retest);
	suite.add_test("kad_udpfw_recheck_invalidates", test_udpfw_recheck_invalidates_outstanding_probes);
	suite.add_test("kad_udpfw_round_bumps", test_udpfw_round_bumps_on_fresh_rounds);
	suite.add_test("kad_udpfw_used_bounded", test_udpfw_used_history_bounded_and_rotates);
	suite.add_test("kad_udpfw_stop_resets", test_udpfw_stop_resets_everything);
	suite.add_test("kad_udpfw_tcp_independent", test_udpfw_tcp_state_independent);
	suite.add_test("kad_udpfw_status_distinct", test_udpfw_result_status_values_distinct);
	suite.add_test("kad_udpfw_search_once_per_round", test_udpfw_search_is_wanted_once_per_round);
	suite.add_test("kad_udpfw_search_retry", test_udpfw_search_retry_only_without_candidates);
	suite.add_test("kad_udpfw_stale_close_wrong_round", test_udpfw_stale_close_wrong_round_ignored);
	suite.add_test("kad_udpfw_search_stops_when_done", test_udpfw_search_stops_when_round_finished);
	suite.add_test("kad_udpfw_search_lifetime", test_udpfw_search_lifetime);
	suite.add_test("kad_udpfw_possible_list", test_udpfw_possible_newest_first_bounded_deduped);
	suite.add_test("kad_udpfw_query_next_rules", test_udpfw_query_next_applies_emule_rules);
	suite.add_test("kad_udpfw_query_next_dial_failure", test_udpfw_query_next_dial_failure_frees_slot_and_tries_next);
	suite.add_test("kad_udpfw_query_next_cap", test_udpfw_query_next_never_exceeds_clients_to_ask);
	suite.add_test("kad_udpfw_query_next_round_history", test_udpfw_query_next_skips_ips_of_earlier_rounds_only_within_round);
	suite.add_test("kad_udpfw_timeout_from_search_start", test_udpfw_timeout_runs_from_search_start_without_any_probe);
}

ENVY_REGISTER_TEST_MODULE(register_kad_udp_firewall_tester_smoke_tests);
