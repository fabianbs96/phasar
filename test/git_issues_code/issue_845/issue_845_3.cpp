void run();

// https://github.com/secure-software-engineering/phasar/issues/845
int main() {
  run();
}

// activity_cross_method_member — minimal reproducer for the
// cross-method `this->member` taint-loss pattern identified by the
// 2026-06-15 example_activity matrix experiment.
//
// Shape (exact user wording):
//   so = source()
//   a.so_member = so
//   a.foo()                  // foo body: this->si_member = this->so_member
//   si = a.si_member
//   sink(si)
//
// Two fields per side so the field-sensitive solvers can be measured
// against the field-insensitive ones (the asilb-side fields carry no
// taint by construction; an over-approximating combo would flag them
// too).
//
// Truth:
//   sink_qm     IS reached (so_qm    is sourced; foo() copies it through
//                           to si_qm; run() passes that to sink_qm).
//   sink_asilb  NOT reached (so_asilb is clean; foo() copies the clean
//                           value to si_asilb; sink reads a clean value).

extern "C" int source_qm();
extern "C" void sink_qm(int);
extern "C" void sink_asilb(int);

struct A
{
    int so_qm;
    int so_asilb;
    int si_qm;
    int si_asilb;

    // The cross-method boundary under test. Direct member writes from
    // members read via `this->`. PhASAR's ide-xtaint store-flow does
    // not propagate the harness's `a.so_qm = …` taint into the
    // `this->so_qm` load here under any alias backend; ifds-taint
    // catches it by collapsing all field IDs of A to one location.
    __attribute__ ((noinline))

    void foo()
    {
        si_qm = so_qm;
        si_asilb = so_asilb;
    }
};

void run()
{
    A a;

    int so = source_qm();
    a.so_qm = so;
    a.so_asilb = 0;

    a.foo();

    int si = a.si_qm;
    sink_qm(si);
    sink_asilb(a.si_asilb);
}

// This file is not integrated in the CMakeLists.txt; below run-commands compile it on-the-fly

// RUN: %clang %s -S -emit-llvm -g -w -o %t
// RUN: not --crash %phasar-cli --data-flow-analysis=ide-xtaint --module %t --analysis-config %config/phasar-source-sink-function.json | FileCheck %s
// CHECK: ===== IDEExtendedTaintAnalysis-Results =====
