#pragma once
// The connection between two players: over UDP, straight to each other or through the server (server/un3_server.cpp).
#include "ps2/rollback.hpp"

#include <string>
#include <vector>

namespace ps2::rollback::net {

struct Start { int player = 0; std::uint32_t time = 0; int delay = 2; bool wide = false; };   // wide: in, this player's 16:9 view; out, whether both have it

// spec: "server=host:port;room=CODE;name=NAME", "steam=1;room=CODE", "host=PORT" or "join=ADDRESS:PORT". Blocks until both are ready. Each player's own
// memory card goes to the other one: mine there, theirs here. False with a reason when it cannot be done.
bool connect(const std::string &spec, std::uint64_t version, const std::vector<std::uint8_t> &mine, std::vector<std::uint8_t> &theirs, int delay, Start &start, std::string &why);

// GekkoNet's packets, as they are
void send(const void *data, std::size_t size);
bool receive(std::vector<std::uint8_t> &data, bool &bye);   // one, does not wait; bye: the other one has left
void bye();
double silence_ms();                    // since the other one was last heard
const char *route();

}
