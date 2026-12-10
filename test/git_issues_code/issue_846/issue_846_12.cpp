void run();

// https://github.com/secure-software-engineering/phasar/issues/846
int main() {
  run();
}

// struct_copy_memcpy — a whole-struct assignment (fan_ = message) that the
// compiler lowers to a single `llvm.memcpy`. A field tainted in the source must
// land on the SAME field of the destination; a sibling field must stay clean.
//
// The memcpy used to drop per-field taint: it routed through the generic store
// path, which appended the source field's offset path to the dest-BUFFER
// pointer and produced a non-canonical offset vector that a later flattened
// load couldn't match. The whole copy silently lost field taint — the real
// activity had to expand `fan_ = message.data` into 14 explicit per-field
// stores to work around it.
//
// Fixed by phasar 8f9d43139 (getSummaryFlowFunction rebases each source-buffer
// field onto the dest with withTransferFrom -> canonical flattened offset,
// base-match at any nesting depth).
//
// The struct is intentionally large (borders[256]) so the assignment stays an
// `llvm.memcpy` at -O2 rather than being scalarised into per-field stores.
//
// Truth: sink_qm IS reached (the qm field is copied through the memcpy);
//        sink_asilb is NOT reached (the sibling field is untainted).

extern "C" int source_qm();
extern "C" void sink_qm(int);
extern "C" void sink_asilb(int);

struct Border
{
    int qm;
    int asilb;
    int pad[4];
};

struct Data
{
    int header;
    Border borders[256];
};

class Activity
{
public:
    Data fan_;

    __attribute__ ((noinline))

    void init(const Data& message)
    {
        fan_ = message; // whole-struct copy -> llvm.memcpy
        sink_qm(fan_.borders[0].qm); // TP: tainted field copied through
        sink_asilb(fan_.borders[0].asilb); // sibling field: must NOT leak
    }
};

void run()
{
    Data msg{};
    msg.borders[0].qm = source_qm(); // taint exactly one field
    Activity a;
    a.init(msg);
}

// This file is not integrated in the CMakeLists.txt; below run-commands compile it on-the-fly

// RUN: %clang %s -S -emit-llvm -g -w -o %t
// RUN: not --crash %phasar-cli --data-flow-analysis=ide-xtaint --module %t --analysis-config %config/phasar-source-sink-function.json | FileCheck %s
// CHECK: ===== IDEExtendedTaintAnalysis-Results =====
