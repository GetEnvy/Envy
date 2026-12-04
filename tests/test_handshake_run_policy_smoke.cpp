//
// test_handshake_run_policy_smoke.cpp
//
// CHandshake::OnRun verdicts: keep, time out, or drop silently once another
// object took the socket over. Synthetic data only.
//
// This file is part of Envy (getenvy.com) (C) 2016-2026
// SPDX-License-Identifier: AGPL-3.0-or-later
//

#include "test_framework.h"
#include "../Envy/HandshakeRunPolicy.h"

namespace
{
constexpr uint32_t kTimeout = 40 * 1000;

bool test_keep_until_timeout()
{
	return HandshakeRunPolicy(true, 1000, 1000, kTimeout) == HandshakeRunVerdict::Keep &&
	       HandshakeRunPolicy(true, 1000 + kTimeout, 1000, kTimeout) == HandshakeRunVerdict::Keep &&
	       HandshakeRunPolicy(true, 1000 + kTimeout + 1, 1000, kTimeout) == HandshakeRunVerdict::TimedOut;
}

// The round-3 symptom: the socket was handed to a CEDClient, the husk then
// reported a timeout 41 s later. A handed-off husk must never time out.
bool test_handed_off_never_times_out()
{
	return HandshakeRunPolicy(false, 1000, 1000, kTimeout) == HandshakeRunVerdict::HandedOff &&
	       HandshakeRunPolicy(false, 1000 + 41 * 1000, 1000, kTimeout) == HandshakeRunVerdict::HandedOff;
}

bool test_tick_wraparound()
{
	const uint32_t start = 0xFFFFFF00u;
	return HandshakeRunPolicy(true, start + 5000u, start, kTimeout) == HandshakeRunVerdict::Keep &&
	       HandshakeRunPolicy(true, start + kTimeout + 2u, start, kTimeout) == HandshakeRunVerdict::TimedOut;
}
} // namespace

void register_handshake_run_policy_smoke_tests(TestSuite& suite)
{
	suite.add_test("handshake_keep_until_timeout", test_keep_until_timeout);
	suite.add_test("handshake_handed_off_never_times_out", test_handed_off_never_times_out);
	suite.add_test("handshake_tick_wraparound", test_tick_wraparound);
}

ENVY_REGISTER_TEST_MODULE(register_handshake_run_policy_smoke_tests);
