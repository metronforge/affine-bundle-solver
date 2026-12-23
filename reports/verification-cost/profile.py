"""Insert diagnostic clocks only into disposable copies."""
from pathlib import Path
import sys
dest = Path(sys.argv[1])
head = '''
typedef unsigned long long Tick;
extern Tick tick(void);
extern Tick times[5];
static int timed_round(int mode) {
    Tick start=tick();
    int code=fesetround(mode);
    times[2]+=tick()-start;
    return code;
}
static void *timed_alloc(size_t size) {
    Tick start=tick();
    void *p=malloc(size);
    times[3]+=tick()-start;
    return p;
}
'''
s = Path("src/status_certificate.c").read_text()
s = s.replace("fesetround(", "timed_round(").replace("malloc(", "timed_alloc(")
for e in ("elo", "ehi"):
    call = f"unique_row_pass(w->packed_lu, n, lr, w->scale[ks], arow, evec, {e});"
    assert s.count(call) == 1
    s = s.replace(call, "{ Tick t=tick(); " + call + " times[0]+=tick()-t; }")
i = s.index("for (int j", s.index("evec, ehi);"))
j = s.index("#ifdef ABS_TEST_UNIQUE_ROW_HOOK", i)
s = s[:i] + "Tick tf=tick();\n" + s[i:j] + "times[1]+=tick()-tf;\n" + s[j:]
(dest/"profile.c").write_text("#include <fenv.h>\n#include <stdlib.h>\n"+head+s)
s = Path("src/candidate_check.c").read_text()
line = "double row_norm_lower = norm_directed(row, n, FE_DOWNWARD);"
assert s.count(line) == 1
(dest/"norm.c").write_text(head.split("static int")[0] +
    s.replace(line, "Tick t=tick(); " + line + " times[4]+=tick()-t;"))
