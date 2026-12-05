#!/usr/bin/env python3
"""BitVault 8.27.0 regtest test of the 1 billion fork - three real nodes, nothing touches mainnet.
Usage: python3 rt-mint.py /path/to/bitvaultd /path/to/bitvault-cli
n0, n1: 8.27.0 rules. n2: 8.26.16 rules (no fork) - it must stop at the fork block.
Checks: (1) the fork happens in exactly one block: the first with height >= H AND parent median time past >= T;
(2) right after it, gettxoutsetinfo shows exactly 1,000,000,000 BVT on both 8.27.0 nodes; (3) the 52 outputs have the
right amounts (25 x 10M partners, 120M founder, 130M team, market shares the rest); (4) a fork-height block without
those outputs is refused (bad-cb-mint) and an 8.26.16 node refuses the fork block; (5) no second mint; (6) undoing and
redoing the fork block lands on exactly 1B again; (7) a restart with deep block checks still works."""
import base64, json, os, shutil, subprocess, sys, time, urllib.request
from decimal import Decimal

BITVAULTD, CLI = sys.argv[1], sys.argv[2]
ROOT = "/tmp/bvt_rt_mint"
H = 400                      # -bvtmintheight
M0 = 1800000000              # mocktime start
T = M0 + 60 * 420            # -bvtminttime: the parent's median time past reaches it around height 426
T16 = M0 + 60 * 150          # 8.26.16 rules switch on earlier, like on mainnet
ALGOS = ["sha256d", "scrypt", "groestl", "skein", "qubit", "odo"]
KEY = "00" * 31 + "01"       # regtest validator key
ONE_B = Decimal("1000000000.00000000")
FAIL = []
PARTNER, FOUNDER, TEAM = Decimal(10_000_000), Decimal(120_000_000), Decimal(130_000_000)


def node_dir(i): return f"{ROOT}/n{i}"


def start(i, mint=True, extra=()):
    d = node_dir(i); os.makedirs(f"{d}/regtest", exist_ok=True)
    for f in (f"{d}/validator.key", f"{d}/regtest/validator.key"): open(f, "w").write(KEY + "\n")
    rules = f"bvtv16height=150\nbvtv16time={T16}\n" + (f"bvtmintheight={H}\nbvtminttime={T}\n" if mint else "")
    open(f"{d}/bitvault.conf", "w").write(
        f"regtest=1\n[regtest]\nserver=1\nrpcuser=t\nrpcpassword=t\nrpcport={19870 + i}\nport={19880 + i}\n"
        f"listen=1\nfallbackfee=0.0001\ndebug=validation\n" + rules)
    subprocess.run([BITVAULTD, f"-datadir={d}", "-daemon", *extra], check=True, stdout=subprocess.DEVNULL)


def rpc(i, method, *params, wallet=None):
    url = f"http://127.0.0.1:{19870 + i}/" + (f"wallet/{wallet}" if wallet else "")
    req = urllib.request.Request(url, json.dumps({"jsonrpc": "1.0", "id": "t", "method": method, "params": list(params)}).encode(),
                                 {"Authorization": "Basic " + base64.b64encode(b"t:t").decode(), "Content-Type": "application/json"})
    try: r = json.loads(urllib.request.urlopen(req, timeout=600).read(), parse_float=Decimal)
    except urllib.error.HTTPError as e: r = json.loads(e.read(), parse_float=Decimal)
    if r.get("error"): raise RuntimeError(f"n{i} {method}: {r['error']}")
    return r["result"]


def wait_rpc(i):
    for _ in range(90):
        try: return rpc(i, "getblockcount")
        except Exception: time.sleep(1)
    raise RuntimeError(f"node {i} did not start")


def check(cond, text):
    print(("  PASS  " if cond else "  FAIL  ") + text); (None if cond else FAIL.append(text))


def mock(t, nodes=(0, 1, 2)):
    for i in nodes:
        try: rpc(i, "setmocktime", t)
        except Exception: pass


def tip(i): return rpc(i, "getbestblockhash")
def height(i): return rpc(i, "getblockcount")
def supply(i): return rpc(i, "gettxoutsetinfo", "none")["total_amount"]
def log_has(i, text): return text in open(f"{node_dir(i)}/regtest/debug.log", errors="replace").read()


def synced(nodes=(0, 1), timeout=60):
    for _ in range(timeout * 2):
        if len({tip(i) for i in nodes}) == 1: return True
        time.sleep(0.5)
    return False


for i in (0, 1, 2):   # stop nodes left over from an earlier run
    try: rpc(i, "stop"); time.sleep(3)
    except Exception: pass
shutil.rmtree(ROOT, ignore_errors=True)
start(0); start(1, extra=[f"-connect=127.0.0.1:{19880}"]); start(2, mint=False, extra=[f"-connect=127.0.0.1:{19880}"])
for i in (0, 1, 2): wait_rpc(i)
print(f"nodes up: n0, n1 = 8.27.0 (fork at height >= {H} and median time past >= {T}); n2 = 8.26.16 rules")
rpc(0, "createwallet", "w"); A = rpc(0, "getnewaddress", "", "bech32", wallet="w")
rpc(2, "createwallet", "w"); A2 = rpc(2, "getnewaddress", "", "bech32", wallet="w")

# 1. mine to the block before the fork, checking the flag on n0 and n1 at every height
t = M0
fork_h = None
while True:
    t += 60; mock(t)
    h = height(0); mtp = rpc(0, "getblockheader", tip(0))["mediantime"]
    prev_mtp = rpc(0, "getblockheader", rpc(0, "getblockheader", tip(0))["previousblockhash"])["mediantime"] if h > 0 else 0
    want = h + 1 >= H and mtp >= T and not (h >= H and prev_mtp >= T)
    synced((0, 1))
    flags = [rpc(i, "getmininginfo")["bvt_mint"]["next_block_is_fork"] for i in (0, 1)]
    if flags != [want, want]: check(False, f"fork flag at tip {h}: {flags}, expected {want}")
    if want: fork_h = h + 1; break
    rpc(0, "generatetoaddress", 1, A, 100000000, ALGOS[h % len(ALGOS)])
check(synced((0, 1, 2)), f"all three nodes agree up to block {height(0)} (the block before the fork)")
check(fork_h is not None and fork_h > H, f"fork block is {fork_h}: first height >= {H} whose parent median time past >= {T}")
before = supply(0)
print(f"  supply before the fork: {before} BVT")

# 2. the template for the fork block lists the 52 outputs
tmpl = rpc(0, "getblocktemplate", {"rules": ["segwit"]})
outs = tmpl.get("bvt_mint_outputs", [])
check(len(outs) == 52, f"getblocktemplate lists {len(outs)} fork outputs (want 52)")

# 3. n2 (8.26.16 rules) goes off on its own and mines a fork-height block without the outputs
rpc(2, "setnetworkactive", False); time.sleep(1)
blk2 = rpc(2, "generatetoaddress", 1, A2, 100000000, "sha256d")[0]
raw2 = rpc(2, "getblock", blk2, 0)
r = rpc(0, "submitblock", raw2)
check(r == "bad-cb-mint", f"n0 refuses a fork-height block without the 52 outputs: submitblock -> {r}")

# 4. n0 mines the fork block
mint_hash = rpc(0, "generatetoaddress", 1, A, 100000000, "scrypt")[0]
check(synced((0, 1)), "n1 accepts n0's fork block")
after = supply(0)
check(after == ONE_B, f"supply right after the fork block on n0: {after} (want exactly {ONE_B})")
check(supply(1) == ONE_B, f"supply right after the fork block on n1: {supply(1)}")
cb = rpc(0, "getblock", mint_hash, 2)["tx"][0]
mint_vals = [o["value"] for o in cb["vout"] if o["scriptPubKey"]["hex"] in {x["scriptPubKey"] for x in outs}]
check(len(mint_vals) == 52, f"fork block coinbase pays {len(mint_vals)} fork outputs")
check(mint_vals[:25] == [PARTNER] * 25, "25 partner wallets get 10,000,000 BVT each")
check(mint_vals[50] == FOUNDER and mint_vals[51] == TEAM, "founder 120,000,000 and team 130,000,000")
market = mint_vals[25:50]
check(max(market[1:]) == min(market[1:]) and market[0] - market[1] < Decimal("0.00000025"), f"25 market wallets share the rest equally ({market[1]} each)")
check(log_has(0, "BVT_MINT: 1 billion fork at height"), "n0 logged the fork")

rpc(2, "setnetworkactive", True)

# 6. no second mint: 20 more blocks add only normal rewards
s0 = supply(0)
for k in range(20):
    t += 60; mock(t); rpc(0, "generatetoaddress", 1, A, 100000000, ALGOS[k % len(ALGOS)])
    if rpc(0, "getmininginfo")["bvt_mint"]["next_block_is_fork"]: check(False, "fork flag came back after the fork")
s20 = supply(0)
check(ONE_B < s20 < ONE_B + 1000000, f"20 blocks later: {s20} BVT (normal block rewards only, no second mint)")
check(synced((0, 1)), "n1 still follows")

# 5. the 8.26.16 node refuses the fork block once n0's chain is longer than its own
for _ in range(60):
    if log_has(2, "bad-cb-amount"): break
    time.sleep(1)
check(tip(2) == blk2 and log_has(2, "bad-cb-amount"), "n2 (8.26.16 rules) refuses the fork block (bad-cb-amount) and stays on its own block - old nodes stop here")

# 7. undo and redo the fork block on n0
rpc(0, "invalidateblock", mint_hash)
check(supply(0) == before, f"with the fork block undone, supply is back to {supply(0)} (was {before})")
check(rpc(0, "getmininginfo")["bvt_mint"]["next_block_is_fork"], "the next block is the fork block again")
alt = rpc(0, "generatetoaddress", 1, A, 100000000, "groestl")[0]
check(alt != mint_hash and supply(0) == ONE_B, f"a different fork block also lands on exactly {ONE_B}: {supply(0)}")
rpc(0, "reconsiderblock", mint_hash)
check(supply(0) == s20 and tip(0) == tip(1), "back on the longer chain, same supply as before")

# 8. restart n1 with deep block checks over the fork block
rpc(1, "stop"); time.sleep(5)
start(1, extra=[f"-connect=127.0.0.1:{19880}", "-checklevel=4", "-checkblocks=40", f"-mocktime={t}"]); wait_rpc(1)
check(supply(1) == s20, f"n1 restarts with -checklevel=4 over the fork block, supply {supply(1)}")

for i in (0, 1, 2):
    try: rpc(i, "stop")
    except Exception: pass
print("\nRESULT: " + ("ALL PASSED" if not FAIL else f"{len(FAIL)} FAILED: " + "; ".join(FAIL)))
sys.exit(1 if FAIL else 0)
