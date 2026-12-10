void run();

// https://github.com/secure-software-engineering/phasar/issues/852
int main() {
  run();
}

// Optimizer-sensitive implicit-flow regression.
//
// Source semantics:
//   output.qualifier = input.qualifier == kOk ? kOk : kNotAvailable;
//
// At -O2 the successful assignment from input.qualifier is folded to the
// constant kOk because that branch proves input.qualifier == kOk. Both stores
// therefore contain constants; the source dependency survives only in the
// controlling branch condition. IDE-XTaint must preserve that dependency
// without tainting the unrelated store after the branches merge.

extern "C" int source_qm();
extern "C" void sink_qm(int);
extern "C" void sink_asilb(int);

namespace
{
    constexpr int kOk = 1;
    constexpr int kNotAvailable = 4;

    struct Input
    {
        int qualifier;
    };

    struct Output
    {
        int qualifier;
        int unrelated;
    };

    __attribute__ ((noinline))

    void update(const Input& input, Output& output)
    {
        if (input.qualifier == kOk)
        {
            output.qualifier = input.qualifier;
            asm volatile("" : : "m"(output.qualifier) : "memory");
        }
        else
        {
            output.qualifier = kNotAvailable;
            asm volatile("" : : "m"(output.qualifier) : "memory");
        }

        output.unrelated = 0;
    }
} // namespace

void run()
{
    Input input{};
    input.qualifier = source_qm();

    Output output{};
    update(input, output);

    sink_qm(output.qualifier);
    sink_asilb(output.unrelated);
}

// This file is not integrated in the CMakeLists.txt; below run-commands compile it on-the-fly

// RUN: %clang %s -S -emit-llvm -g -w -o %t
// RUN: not --crash %phasar-cli --data-flow-analysis=ide-xtaint --module %t --analysis-config %config/phasar-source-sink-function.json | FileCheck %s
// CHECK: ===== IDEExtendedTaintAnalysis-Results =====
