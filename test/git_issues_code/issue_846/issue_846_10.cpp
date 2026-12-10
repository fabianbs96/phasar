void run();

// https://github.com/secure-software-engineering/phasar/issues/846
int main() {
  run();
}

// activity_member_struct_external_kernel_offset — the external-kernel shape
// (a FREE function converting one member struct to another via member
// pointers), but with the converted members at a NON-ZERO byte offset.
//
// The plain `activity_member_struct_external_kernel` puts `fan_` first, so it
// sits at offset 0 — and offset-0 member pointers transfer fine even without
// the fix. The real example_activity activity has `fan_` behind a
// vtable pointer (byte 8), and THAT non-zero displacement is what the call-edge
// argument transfer used to drop: a fact about `this->fan_.<field>` arrived on
// the callee's formal still carrying the member offset, so the converter read
// it at the wrong byte and the flow vanished (false negative). A leading member
// here reproduces the non-zero offset without needing a vtable.
//
// Fixed by phasar 3ce82bf32 (AbstractMemoryLocationFactory::withTransferToImpl
// subtracts the &this->member displacement when rebasing onto the formal).
//
// Truth: sink_qm IS reached  (fan_.qm copied to polylines_.qm by the kernel);
//        sink_asilb is NOT reached (fan_.asilb is left 0).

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

// Free converter (not a method of the activity) taking member pointers of a
// shared object — exactly the obstacles::ConvertInputToOutput shape.
__attribute__ ((noinline))

static void copy_kernel(const Fan& in, Polylines& out)
{
    out.qm = in.qm;
    out.asilb = in.asilb;
}

class Activity
{
public:
    long lead_; // pushes fan_/polylines_ off offset 0 (byte 8 / 16)
    Fan fan_;
    Polylines polylines_;

    __attribute__ ((noinline))

    void Step()
    {
        copy_kernel(fan_, polylines_); // &this->fan_ and &this->polylines_ at non-zero offsets
    }
};

void run()
{
    Activity a;
    a.lead_ = 0;
    a.fan_.qm = source_qm();
    a.fan_.asilb = 0;
    a.Step();
    sink_qm(a.polylines_.qm);
    sink_asilb(a.polylines_.asilb);
}

// This file is not integrated in the CMakeLists.txt; below run-commands compile it on-the-fly

// RUN: %clang %s -S -emit-llvm -g -w -o %t
// RUN: not --crash %phasar-cli --data-flow-analysis=ide-xtaint --module %t --analysis-config %config/phasar-source-sink-function.json | FileCheck %s
// CHECK: ===== IDEExtendedTaintAnalysis-Results =====
