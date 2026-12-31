#!/usr/bin/env python3
"""A stand-in for retroachievements.org, to test src/retroachievements.cpp without an account or the internet.

  tools/ra_test_server.py [PORT]        then build with -DCT_RA_TEST_HOST=http://127.0.0.1:PORT (8765)

Signs in anyone whose password is "right" and gives a made-up set: one achievement the player has, two that unlock
by themselves some seconds in, one with progress and one that never comes. Prints every request, passwords hidden.
"""
import json
import sys
import time
from http.server import BaseHTTPRequestHandler, HTTPServer
from urllib.parse import parse_qsl

DISC = "e0dc1587750ef747cc873230b96a50bb"  # Crazy Taxi (USA) V1.004
RULES = [
    (1, "Already there", "You had this one before.", 5, "0=1"),
    (2, "Test: ten seconds in", "Unlocks after 600 frames.", 5, "0xH000000=0xH000000.600."),
    (3, "Test: twenty seconds in & <counting>", "Unlocks after 1200 frames, and shows how far it is.", 10, "M:0xH000000=0xH000000.1200."),
    (4, "Never", "This one does not come.", 25, "0=1"),
]


def reply(q):
    r = q.get("r", "")
    if r == "login2":
        if q.get("p") == "right" or q.get("t") == "TESTKEY":
            return 200, {"Success": True, "User": q.get("u", "?"), "Token": "TESTKEY", "Score": 0, "SoftcoreScore": 5, "Messages": 0}
        return 401, {"Success": False, "Error": "Invalid user/password combination. Please try again.", "Code": "invalid_credentials"}
    if q.get("t") != "TESTKEY":
        return 401, {"Success": False, "Error": "no key", "Code": "invalid_credentials"}
    if r == "achievementsets":
        if q.get("m") != DISC:
            return 404, {"Success": False, "Error": "Unknown game", "Code": "not_found"}
        rules = [{"ID": i, "Title": t, "Description": d, "Flags": 3, "Points": p, "MemAddr": m, "Author": "test", "BadgeName": "0",
                  "Created": 0, "Modified": 0} for i, t, d, p, m in RULES]
        return 200, {"Success": True, "GameId": 3399, "Title": "Crazy Taxi", "ConsoleId": 40, "ImageIconUrl": "http://x/Images/0.png",
                     "Sets": [{"AchievementSetId": 1, "GameId": 3399, "Title": None, "Type": "core", "ImageIconUrl": "http://x/Images/0.png",
                               "Achievements": rules, "Leaderboards": []}]}
    if r == "startsession":
        return 200, {"Success": True, "Unlocks": [{"ID": 1, "When": 1000}], "HardcoreUnlocks": [], "ServerNow": int(time.time())}
    if r == "awardachievement":
        return 200, {"Success": True, "Score": 0, "SoftcoreScore": 10, "AchievementID": int(q["a"]), "AchievementsRemaining": 1}
    return 200, {"Success": True}


class Handler(BaseHTTPRequestHandler):
    def do_POST(self):
        q = dict(parse_qsl(self.rfile.read(int(self.headers.get("Content-Length", 0))).decode()))
        status, body = reply(q)
        print(status, {k: "***" if k == "p" else v for k, v in q.items()}, "|", self.headers.get("User-Agent"), flush=True)
        data = json.dumps(body).encode()
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    do_GET = do_POST

    def log_message(self, *a):
        pass


HTTPServer(("127.0.0.1", int(sys.argv[1]) if len(sys.argv) > 1 else 8765), Handler).serve_forever()
