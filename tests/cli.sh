#!/bin/sh
set -eu

abbot=$1
case $abbot in
    /*) ;;
    *) abbot=$(cd "$(dirname "$abbot")" && pwd)/$(basename "$abbot") ;;
esac

root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"

fail() {
    printf 'cli test failed: %s\n' "$1" >&2
    exit 1
}

out=$(printf '2026\n' | "$abbot" run examples/easter.cps --error-rate 0)
[ "$out" = "$(printf '4\n5')" ] || fail "easter 2026"

out=$(printf '2024\n' | "$abbot" run examples/easter.cps --error-rate 0 --prayer 0)
[ "$out" = "$(printf '3\n31')" ] || fail "easter 2024"

out=$("$abbot" run examples/sum.cps --error-rate 0)
[ "$out" = "55" ] || fail "sum"

out=$("$abbot" book examples/sum.cps)
first=$(printf '%s\n' "$out" | head -n 1)
[ "$first" = "I. Write 0 in hole A." ] || fail "book"

"$abbot" check examples/easter.cps || fail "check"

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

cat >"$tmp/bad.cps" <<'EOF'
I. Add B to A.
II. If B is not empty, return to line X.
EOF
if "$abbot" check "$tmp/bad.cps" 2>"$tmp/err"; then fail "bad book accepted"; fi
grep -q "no label X" "$tmp/err" || fail "bad book error message"

cat >"$tmp/zero.cps" <<'EOF'
Write 5 in hole A.
Write 0 in hole B.
Divide A by B.
Ring the bell.
EOF
if "$abbot" run "$tmp/zero.cps" >"$tmp/out" 2>"$tmp/err"; then fail "heresy accepted"; fi
grep -q "HERESY at line III" "$tmp/err" || fail "heresy line"
grep -q "divided by nothing" "$tmp/err" || fail "heresy message"

"$abbot" run examples/sum.cps --error-rate 0 --stats >"$tmp/out" 2>"$tmp/err"
[ "$(cat "$tmp/out")" = "55" ] || fail "sum stdout polluted by stats"
grep -q "^runtime: " "$tmp/err" || fail "stats runtime"
grep -q "34 instructions" "$tmp/err" || fail "stats instructions"

"$abbot" run examples/sum.cps --error-rate 0 --trace >"$tmp/out" 2>"$tmp/err"
[ "$(wc -l <"$tmp/err" | tr -d ' ')" = "34" ] || fail "trace line count"

if "$abbot" nope >"$tmp/out" 2>"$tmp/err"; then fail "unknown command"; fi
if "$abbot" run >"$tmp/out" 2>"$tmp/err"; then fail "missing book"; fi
if "$abbot" run examples/sum.cps --error-rate 10001 >"$tmp/out" 2>"$tmp/err"; then fail "bad option"; fi
if "$abbot" run examples/sum.cps --bogus 3 >"$tmp/out" 2>"$tmp/err"; then fail "unknown option"; fi

if printf 'notanumber\n' | "$abbot" run examples/easter.cps >"$tmp/out" 2>"$tmp/err"; then fail "bad input accepted"; fi
grep -q "HERESY at line I" "$tmp/err" || fail "bad input heresy"

"$abbot" help >/dev/null || fail "help"
"$abbot" version >/dev/null || fail "version"
printf 'cli checks passed\n'
