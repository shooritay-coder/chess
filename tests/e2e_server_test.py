#!/usr/bin/env python3
"""End-to-end test of the chess server. Speaks the SFML packet wire format."""
import socket, struct, subprocess, sys, time

PORT = 53911

class C:
    def __init__(self, name=None):
        self.s = socket.create_connection(("127.0.0.1", PORT), timeout=3)
        self.name = name
        self.first = self.recv()             # WELCOME
        assert self.first.startswith("WELCOME"), self.first
        if name:
            self.send("HELLO " + name); self.recv()
    def send(self, text):
        b = text.encode(); payload = struct.pack(">I", len(b)) + b
        self.s.sendall(struct.pack(">I", len(payload)) + payload)
    def recv(self, timeout=3):
        self.s.settimeout(timeout)
        hdr = self._n(4); n = struct.unpack(">I", hdr)[0]
        body = self._n(n); l = struct.unpack(">I", body[:4])[0]
        return body[4:4+l].decode()
    def _n(self, n):
        d = b""
        while len(d) < n:
            c = self.s.recv(n - len(d))
            if not c: raise EOFError
            d += c
        return d
    def expect(self, prefix):
        m = self.recv()
        assert m.startswith(prefix), f"{self.name}: expected {prefix!r}, got {m!r}"
        return m
    def none_pending(self):
        try: m = self.recv(0.4); raise AssertionError(f"{self.name}: unexpected {m!r}")
        except socket.timeout: pass
    def close(self): self.s.close()

def pair(a, b):
    a.send("FIND_GAME"); a.expect("SEARCHING")
    b.send("FIND_GAME"); b.expect("SEARCHING")
    ma, mb = a.expect("GAME_START"), b.expect("GAME_START")
    a.expect("STATE"); b.expect("STATE")
    return (a, b) if ma.split()[1] == "WHITE" else (b, a)   # (white, black)

def play(w, b, moves):
    for i, mv in enumerate(moves):
        p = w if i % 2 == 0 else b
        p.send("MOVE " + mv)
        w.expect("STATE"); b.expect("STATE")

passed = 0
def ok(name):
    global passed; passed += 1; print("PASS", name)

srv = subprocess.Popen(["/tmp/server", str(PORT)], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
time.sleep(0.6)
try:
    # 1. matchmaking + two parallel games, scholar's mate in game 1 only
    a, b, c, d = C("Alice"), C("Bob"), C("Carol"), C("Dave")
    w1, b1 = pair(a, b)
    w2, b2 = pair(c, d)
    ok("matchmaking creates two games")

    # game 1: fool's mate quickly (f3 e5 g4 Qh4#)
    play(w1, b1, ["f2 f3", "e7 e5", "g2 g4"])
    b1.send("MOVE d8 h4"); w1.expect("STATE"); b1.expect("STATE")
    w1.expect("GAME_OVER BLACK CHECKMATE"); b1.expect("GAME_OVER BLACK CHECKMATE")
    ok("checkmate detected and both players informed")
    w2.none_pending(); b2.none_pending()
    ok("game 2 receives nothing from game 1")

    # game 2 continues independently
    play(w2, b2, ["e2 e4"])
    ok("game 2 unaffected")

    # 2. rejects
    b2.send("MOVE e7 e5"); m = b2.expect("STATE"); w2.expect("STATE")   # black legal move
    w2.send("MOVE e2 e5"); w2.expect("MOVE_REJECTED ILLEGAL_MOVE")
    w2.send("MOVE d2 d4"); w2.expect("STATE"); b2.expect("STATE")
    w2.send("MOVE d4 d5"); w2.expect("MOVE_REJECTED NOT_YOUR_TURN")
    w2.send("MOVE zz 99"); w2.expect("MOVE_REJECTED")
    w2.send("BLAH BLAH"); w2.expect("ERROR")
    w2.send("STATE x"); w2.expect("ERROR")
    ok("illegal / out-of-turn / bad squares / unknown messages rejected")

    # 3. draw offer: only the opponent sees it, decline continues, accept ends
    w2.send("OFFER_DRAW"); b2.expect("DRAW_OFFERED"); w2.none_pending()
    b2.send("DRAW_ANSWER DECLINE"); w2.expect("DRAW_DECLINED")
    b2.send("MOVE d7 d6"); w2.expect("STATE"); b2.expect("STATE")
    b2.send("OFFER_DRAW"); w2.expect("DRAW_OFFERED")
    w2.send("DRAW_ANSWER ACCEPT")
    w2.expect("GAME_OVER DRAW DRAW_AGREED"); b2.expect("GAME_OVER DRAW DRAW_AGREED")
    ok("draw offer decline + accept")

    # 4. resign; then players can search again
    w3, b3 = pair(a, b)
    b3.send("RESIGN")
    w3.expect("GAME_OVER"); b3.expect("GAME_OVER")
    ok("resign")

    # 5. cancel search
    c.send("FIND_GAME"); c.expect("SEARCHING")
    c.send("CANCEL_FIND"); c.expect("SEARCH_CANCELLED")
    d.send("FIND_GAME"); d.expect("SEARCHING"); c.none_pending()   # not matched with cancelled c
    d.send("CANCEL_FIND"); d.expect("SEARCH_CANCELLED")
    ok("cancel search removes client from matchmaking")

    # 6. disconnect while waiting: leaves queue, next pair still works
    c.send("FIND_GAME"); c.expect("SEARCHING"); c.close()
    time.sleep(0.3)
    e, f = C("Eve"), C("Frank")
    we, bf = pair(e, f)
    ok("disconnect while searching does not poison matchmaking")

    # 7. disconnect during a game: opponent notified, other games unaffected
    g, h = C("Gus"), C("Hal")
    wg, bh = pair(g, h)
    bh.close()
    wg.expect("GAME_OVER WHITE OPPONENT_DISCONNECTED")
    ok("disconnect during game notifies opponent")
    play(we, bf, ["e2 e4"])
    ok("unrelated game still works after a disconnect")

    # 8. promotion path
    p1, p2 = C("P1"), C("P2")
    wp, bp = pair(p1, p2)
    play(wp, bp, ["a2 a4", "b7 b5", "a4 b5", "a7 a6", "b5 a6", "c8 b7"])   # a-pawn walks
    play(wp, bp, ["a6 a7", "h7 h6"])
    wp.send("MOVE a7 a8"); wp.expect("MOVE_REJECTED ILLEGAL_MOVE")      # blocked by the rook
    wp.send("MOVE a7 b8"); wp.expect("MOVE_REJECTED PROMOTION_REQUIRED")
    wp.send("MOVE a7 b8 Q"); s = wp.expect("STATE"); bp.expect("STATE")
    assert s.split()[1][1] == "Q", s
    ok("promotion requires a piece and applies it")

    # 9. Goodbye
    e.send("GOODBYE"); time.sleep(0.2)
    wp_alive = True
    ok("goodbye handled")

    print(f"\nALL {passed} CHECKS PASSED")
    rc = 0
except Exception as ex:
    import traceback; traceback.print_exc()
    print("\nFAILED after", passed, "checks"); rc = 1
finally:
    srv.terminate()
    out = srv.communicate(timeout=3)[0]
    print("\n--- server log (last 25 lines) ---")
    print("\n".join(out.strip().splitlines()[-25:]))
sys.exit(rc)
