#!/usr/bin/env python3
"""Small PS2 integration delta on top of the pinned GR33N/libpeer patch."""
import os,sys
root=sys.argv[1]
def edit(path,old,new):
 p=os.path.join(root,path);s=open(p,encoding="utf-8").read();n=s.count(old)
 if n!=1: raise SystemExit(f"PS2 libpeer patch: {path}: anchor count {n}, expected 1: {old[:160]!r}")
 open(p,"w",encoding="utf-8").write(s.replace(old,new))
# Stats hook used by Orbita's receiver UI.
edit("peer_connection.c",
"""  uint32_t remote_assrc;
  uint32_t remote_vssrc;
  uint32_t rtcp_last_sr_lsr;
  uint32_t rtcp_last_sr_time;
  uint32_t srtp_errors; /* PS2/Orbita diagnostics */
};""",
"""  uint32_t remote_assrc;
  uint32_t remote_vssrc;
  uint32_t srtp_errors; /* PS2/Orbita diagnostics */
};

uint32_t peer_connection_get_srtp_errors(PeerConnection* pc) {
  return pc ? pc->srtp_errors : 0;
}""")
edit("peer_connection.h",
"""PeerConnectionState peer_connection_get_state(PeerConnection* pc);""",
"""int peer_connection_get_state(PeerConnection* pc);
uint32_t peer_connection_get_srtp_errors(PeerConnection* pc);
void sctp_usrsctp_handle_timers(uint32_t elapsed_ms);""")
# AF_CONN uses the WebRTC thread to pump usrsctp timers: no timer/receive
# worker threads are started on the single-core Emotion Engine.
edit("sctp.c",
"""  usrsctp_init(0, sctp_outgoing_data_cb, NULL);""",
"""  usrsctp_init_nothreads(0, sctp_outgoing_data_cb, NULL);""")
with open(os.path.join(root,"sctp.c"),"a",encoding="utf-8") as f:
 f.write("""
/* PS2SDK: called by Orbita's WebRTC poll loop (no usrsctp timer thread). */
void sctp_usrsctp_handle_timers(uint32_t elapsed_ms) {
  usrsctp_handle_timers(elapsed_ms);
}
""")
# Replace time-seeded rand() for ICE ufrag/password with the PS2 CSPRNG.
edit("ports.h",
"""void ports_sleep_ms(int ms);""",
"""void ports_sleep_ms(int ms);
void ports_random_bytes(void* buf, size_t n);""")
edit("utils.c",
"""  srand(time(NULL));

  for (i = 0; i < len; ++i) {
    s[i] = alphanum[rand() % (sizeof(alphanum) - 1)];
  }""",
"""  unsigned char rnd[256];
  int n = len < (int)sizeof(rnd) ? len : (int)sizeof(rnd);
  ports_random_bytes(rnd, (size_t)n);
  for (i = 0; i < len; ++i) {
    s[i] = alphanum[rnd[i % n] % (sizeof(alphanum) - 1)];
  }""")
print("PS2 libpeer integration hooks applied")
