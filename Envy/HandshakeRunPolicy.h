//
// HandshakeRunPolicy.h
//
// What CHandshake::OnRun does with an incoming handshake object each tick,
// free of MFC and sockets so it can be tested natively.
//
// A CHandshake only sorts out which protocol an incoming connection speaks.
// Once EDClients/BTClients/... OnAccept took the socket over
// (CConnection::AttachTo moves m_hSocket into the new object and leaves
// INVALID_SOCKET behind) the handshake has nothing left to do. Before this
// policy such a husk stayed in the list until the handshake timeout and then
// logged "Timed out handshaking with <ip>" at error level for a connection
// that was working.
//
// This file is part of Envy (getenvy.com) (C) 2016-2026
// SPDX-License-Identifier: AGPL-3.0-or-later
//

#pragma once

#include <cstdint>

enum class HandshakeRunVerdict
{
	Keep,     // still sorting the connection out
	TimedOut, // no protocol recognised within the handshake timeout
	HandedOff // socket belongs to another object now: drop the husk silently
};

// Unsigned wrap-safe elapsed time, same rule as the rest of the tick math.
inline HandshakeRunVerdict HandshakeRunPolicy(bool socketValid, uint32_t now, uint32_t connectedAt, uint32_t timeoutMs)
{
	if (!socketValid)
		return HandshakeRunVerdict::HandedOff;
	return static_cast<uint32_t>(now - connectedAt) > timeoutMs ? HandshakeRunVerdict::TimedOut : HandshakeRunVerdict::Keep;
}
