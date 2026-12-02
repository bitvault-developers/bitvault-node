#!/usr/bin/env python3
"""BitVault 8.26.16 regtest test - two real nodes, nothing touches mainnet.
Usage: python3 rt-v16.py /path/to/bitvaultd /path/to/bitvault-cli
Checks: (1) activation happens exactly at the first block with height >= H AND parent median time past >= T, on both
nodes; (2) each algorithm has its own difficulty (one algo mines 300 blocks fast, the others are not affected);
(3) an idle algorithm eases after 1 hour, then every 30 minutes, and a block at the eased difficulty is accepted;
(4) blocks more than 10 minutes in the future are refused after activation (2 hours before)."""
import base64, json, os, shutil, subprocess, sys, time, urllib.request

BITVAULTD, CLI = sys.argv[1], sys.argv[2]
ROOT = "/tmp/bvt_rt_v16"
H = 300                      # -bvtv16height
M0 = 1800000000              # mocktime start (2027)
T = M0 + 60 * 320            # -bvtv16time: the median time past reaches it around height 325
ALGOS = ["sha256d", "scrypt", "groestl", "skein", "qubit", "odo"]
KEY = "00" * 31 + "01"       # regtest validator key
FAIL = []

def node_dir(i): return f"{ROOT}/n{i}"
def start(i, extra=()):
    d = node_dir(i); os.makedirs(f"{d}/regtest", exist_ok=True)
    for f in (f"{d}/validator.key", f"{d}/regtest/validator.key"): open(f, "w").write(KEY + "\n")
    open(f"{d}/bitvault.conf", "w").write(
        f"regtest=1\n[regtest]\nserver=1\nrpcuser=t\nrpcpassword=t\nrpcport={19840 + i}\nport={19850 + i}\n"
        f"listen=1\nfallbackfee=0.0001\ndebug=validation\nbvtv16height={H}\nbvtv16time={T}\nbvtrealpow=1\n")
    subprocess.run([BITVAULTD, f"-datadir={d}", "-daemon", *extra], check=True, stdout=subprocess.DEVNULL)
def rpc(i, method, *params, wallet=None):
    url = f"http://127.0.0.1:{19840 + i}/" + (f"wallet/{wallet}" if wallet else "")
    req = urllib.request.Request(url, json.dumps({"jsonrpc": "1.0", "id": "t", "method": method, "params": list(params)}).encode(),
                                 {"Authorization": "Basic " + base64.b64encode(b"t:t").decode(), "Content-Type": "application/json"})
    try: r = json.load(urllib.request.urlopen(req, timeout=600))
    except urllib.error.HTTPError as e: r = json.load(e)
    if r.get("error"): raise RuntimeError(f"n{i} {method}: {r['error']}")
    return r["result"]
def wait_rpc(i):
    for _ in range(60):
        try: return rpc(i, "getblockcount")
        except Exception: time.sleep(1)
    raise RuntimeError(f"node {i} did not start")
def check(cond, text):
    print(("  PASS  " if cond else "  FAIL  ") + text); (None if cond else FAIL.append(text))
def mock(t):
    for i in (0, 1): rpc(i, "setmocktime", t)
def mine(algo, t, addr):
    mock(t); return rpc(0, "generatetoaddress", 1, addr, 100000000, algo)
def bits(i, algo): return rpc(i, "getmininginfo")["next_work"][algo]["bits"]
def target(b): b = int(b, 16); return (b & 0xffffff) << (8 * ((b >> 24) - 3))
def synced(timeout=60):
    for _ in range(timeout * 2):
        if rpc(0, "getbestblockhash") == rpc(1, "getbestblockhash"): return True
        time.sleep(0.5)
    return False
def log_has(i, text): return text in open(f"{node_dir(i)}/regtest/debug.log", errors="replace").read()

shutil.rmtree(ROOT, ignore_errors=True)
start(0); start(1, [f"-connect=127.0.0.1:{19850}"])
wait_rpc(0); wait_rpc(1)
print(f"nodes up: 8.26.16 rules from height >= {H} and median time past >= {T}")
rpc(0, "createwallet", "w"); A = rpc(0, "getnewaddress", "", "bech32", wallet="w")
t = M0
# 1. mine up to activation, checking the switch on both nodes at every height
first = None
while True:
    t += 60; mine(ALGOS[rpc(0, "getblockcount") % len(ALGOS)], t, A)
    synced()
    h = rpc(0, "getblockcount"); mtp = rpc(0, "getblockheader", rpc(0, "getbestblockhash"))["mediantime"]
    want = h + 1 >= H and mtp >= T
    got0, got1 = (rpc(i, "getmininginfo")["bvt_v16"]["active_for_next_block"] for i in (0, 1))
    if got0 != want or got1 != want: check(False, f"activation flag at tip {h}: node0 {got0}, node1 {got1}, expected {want}")
    if want and first is None: first = h + 1
    if h == 250:   # 4a. before activation an 11-minute-ahead block is still accepted (2-hour rule)
        rpc(1, "setmocktime", t + 60 - 660); rpc(0, "setmocktime", t + 60); rpc(0, "generatetoaddress", 1, A, 100000000, "sha256d")
        check(synced(20), "before activation: node1 (11 min behind) accepts a block 11 min ahead of its clock"); t += 60
    if h >= first + 20 if first else False: break
check(first is not None and first > H, f"first 8.26.16 block is {first}: the first height >= {H} whose parent median time past >= {T}")
check(synced(), "both nodes on the same tip through activation")
# 2. per-algorithm difficulty: sha256d mines 300 blocks 1.5x faster than its ideal pace, the others stay
before = {a: bits(0, a) for a in ALGOS}
for _ in range(300): t += 560; mine("sha256d", t, A)
synced(120)
after = {a: bits(0, a) for a in ALGOS}
check(target(after["sha256d"]) * 1000 < target(before["sha256d"]), f"sha256d got harder by itself: {before['sha256d']} -> {after['sha256d']}")
for a in ALGOS[1:]:
    check(target(after[a]) >= target(before[a]), f"{a} not made harder by sha256d's blocks ({before[a]} -> {after[a]})")
check(after["groestl"] != after["sha256d"], "groestl and sha256d no longer share one difficulty")
# 3. idle easing: sha256d stops
last = rpc(0, "getblockheader", rpc(0, "getbestblockhash"))["time"]
def at(dt): mock(last + dt); return target(bits(0, "sha256d"))
base = at(60); e3600, e3601, e5400, e7200 = at(3600), at(3601), at(5400), at(7200)
near = lambda x, y: abs(x - y) <= y >> 14
check(e3600 == base, "no easing at exactly 1 hour")
check(near(e3601, base * 2), "x2 just after 1 hour")
check(near(e5400, base * 4), "x4 at 1 h 30 min")
check(near(e7200, base * 8), "x8 at 2 hours")
mock(last + 5400); rpc(0, "generatetoaddress", 1, A, 100000000, "sha256d")
check(rpc(0, "getblockheader", rpc(0, "getbestblockhash"))["time"] >= last + 5400 and synced(), "a block at the eased difficulty is accepted by both nodes")
# 4b. after activation an 11-minute-ahead block is refused, and taken once the clock catches up
t = last + 5460
rpc(1, "setmocktime", t - 660); rpc(0, "setmocktime", t); rpc(0, "generatetoaddress", 1, A, 100000000, "scrypt")
time.sleep(3)
check(rpc(1, "getbestblockhash") != rpc(0, "getbestblockhash") and log_has(1, "time-too-new"),
      "after activation: node1 refuses a block 11 min ahead of its clock (time-too-new)")
mock(t + 60); rpc(0, "generatetoaddress", 1, A, 100000000, "skein")
check(synced(30), "...and takes it once its clock is within 10 minutes")
for i in (0, 1):
    try: rpc(i, "stop")
    except Exception: pass
print("\nRESULT: " + ("ALL PASSED" if not FAIL else f"{len(FAIL)} FAILED: " + "; ".join(FAIL)))
sys.exit(1 if FAIL else 0)
