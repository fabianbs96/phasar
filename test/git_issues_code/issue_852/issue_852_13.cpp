void run();

// https://github.com/secure-software-engineering/phasar/issues/852
int main() {
  run();
}

// Issue 44 — pointer-formal call transfer must not cross disjoint subobjects
// that happen to share the same containing-object base.
//
// Layout on x86-64:
//   Activity::input_  starts at byte 16.
//   Activity::output_ starts at byte 20.
//   Output::unrelated starts at relative byte 16.
//
// The source fact at Activity byte 16 belongs to input_. Before Issue 44,
// ide-xtaint also transferred that fact through the output_ actual argument,
// kept 16 as a formal-relative offset, and mapped it back to
// output_.unrelated. This produces phantom leaks at both unrelated sinks.
//
// Truth:
//   sink_qm          IS reached: copy_kernel intentionally copies input_.qm
//                    to output_.propagated.
//   sink_asilb       is NOT reached: output_.unrelated is initialized clean
//                    and copy_kernel never reads or writes it.
//   sink_asilb_ptr   is NOT reached: pointer-form sink for the same clean
//                    field; models the broader reference activity reference-sink symptom.

extern "C" int source_qm();
extern "C" void sink_qm(int);
extern "C" void sink_asilb(int);
extern "C" void sink_asilb_ptr(const int*);

struct Input
{
    int qm;
};

struct Output
{
    int propagated;
    int padding1;
    int padding2;
    int padding3;
    int unrelated;
};

__attribute__ ((noinline))

static void copy_kernel(const Input& input, Output& output)
{
    output.propagated = input.qm;
}

class Activity
{
public:
    long lead_[2];
    Input input_;
    Output output_;

    __attribute__ ((noinline))

    void step()
    {
        copy_kernel(input_, output_);
    }
};

void run()
{
    Activity activity{};
    activity.input_.qm = source_qm();
    activity.output_.unrelated = 0;

    activity.step();

    sink_qm(activity.output_.propagated);
    sink_asilb(activity.output_.unrelated);
    sink_asilb_ptr(&activity.output_.unrelated);
}

// This file is not integrated in the CMakeLists.txt; below run-commands compile it on-the-fly

// RUN: %clang %s -S -emit-llvm -g -w -o %t
// RUN: not --crash %phasar-cli --data-flow-analysis=ide-xtaint --module %t --analysis-config %config/phasar-source-sink-function.json | FileCheck %s
// CHECK: ===== IDEExtendedTaintAnalysis-Results =====
