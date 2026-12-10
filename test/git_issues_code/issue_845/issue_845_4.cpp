void run();

// https://github.com/secure-software-engineering/phasar/issues/845
int main() {
  run();
}

// activity_member_struct_pointer_indirection — same shape as the polylines
// harness but the field access goes through an intermediate POINTER to
// the struct member (not directly via `a.fan_.X`). Mirrors the helper
// pattern `Fan* p = &a.fan_; p->X = ...` that hides field offsets behind
// a pointer indirection layer.
//
// Field-insensitive analysis (ifds-taint) may collapse `p->qm` and
// `p->asilb` into the same alias class via `p` → FP on sink_asilb.

extern "C" int source_qm();
extern "C" void sink_qm(int);
extern "C" void sink_asilb(int);

struct Fan
{
    int qm;
    int asilb;
};

struct Polylines
{
    int qm;
    int asilb;
};

class Activity
{
public:
    Fan fan_;
    Polylines polylines_;

    __attribute__ ((noinline))

    void Step()
    {
        Fan* in = &fan_;
        Polylines* out = &polylines_;
        out->qm = in->qm;
        out->asilb = in->asilb;
    }
};

void run()
{
    Activity a;

    Fan* fan_ptr = &a.fan_;
    fan_ptr->qm = source_qm();
    fan_ptr->asilb = 0;

    a.Step();

    Polylines* pl_ptr = &a.polylines_;
    sink_qm(pl_ptr->qm);
    sink_asilb(pl_ptr->asilb);
}

// This file is not integrated in the CMakeLists.txt; below run-commands compile it on-the-fly

// RUN: %clang %s -S -emit-llvm -g -w -o %t
// RUN: not --crash %phasar-cli --data-flow-analysis=ide-xtaint --module %t --analysis-config %config/phasar-source-sink-function.json | FileCheck %s
// CHECK: ===== IDEExtendedTaintAnalysis-Results =====
