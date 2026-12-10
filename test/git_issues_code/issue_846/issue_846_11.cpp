void run();

// https://github.com/secure-software-engineering/phasar/issues/846
int main() {
  run();
}

// value_combine_or — a tainted field is combined with another value through a
// bitwise OR and stored into an output field. The result is tainted because one
// operand is.
//
// ide-xtaint's access-path factory only follows SINGLE-operand derivations
// (load / cast / GEP); a binary op / icmp / select has two value operands and
// no single access path, so its result used to be treated as an opaque base
// and never inherited operand taint. The result field silently lost the flow
// (false negative). This mirrors the activity's
//   out.hoo = (uint8_t)classification_type | (uint8_t)position_x.
//
// Fixed by phasar 4a021fe49 (getNormalFlowFunction propagates taint through
// value-COMBINING instructions, mirroring the existing PHINode case; bit-shifts
// are excluded so struct-return field packing doesn't bleed across siblings).
//
// Note the operands are LOADED struct fields, not raw call results — that is
// the case the access-path rebasing actually reaches (and the shape the real
// activity has). A pure-call-result merge (see `arithmetic_merge`) stays a known
// FN for a separate, value-representation reason.
//
// Truth: sink_qm IS reached (qm OR'd into `combined`);
//        sink_asilb is NOT reached (`other` is the non-qm operand only).

extern "C" int source_qm();
extern "C" void sink_qm(int);
extern "C" void sink_asilb(int);

struct In
{
    int a;
    int b;
};

struct Out
{
    int combined;
    int other;
};

__attribute__ ((noinline))

static void convert(const In& in, Out& out)
{
    out.combined = in.a | in.b; // value-combine: tainted in.a OR'd in -> combined tainted
    out.other = in.b; // the untainted operand alone
}

void run()
{
    In in{};
    in.a = source_qm(); // tainted
    in.b = 7; // constant, not tainted
    Out out{};
    convert(in, out);
    sink_qm(out.combined); // TP: combined carries qm via the OR
    sink_asilb(out.other); // other = in.b = 7 -> not a qm leak
}

// This file is not integrated in the CMakeLists.txt; below run-commands compile it on-the-fly

// RUN: %clang %s -S -emit-llvm -g -w -o %t
// RUN: not --crash %phasar-cli --data-flow-analysis=ide-xtaint --module %t --analysis-config %config/phasar-source-sink-function.json | FileCheck %s
// CHECK: ===== IDEExtendedTaintAnalysis-Results =====
