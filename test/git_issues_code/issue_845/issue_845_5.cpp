void run();

// https://github.com/secure-software-engineering/phasar/issues/845
int main() {
  run();
}

// activity_three_sibling_fields — same activity-class shape but with
// THREE sibling fields, only one tainted. Aims to catch field-insensitive
// over-approximation that flags ALL sibling sinks even when only one
// field carries the source. Closer to the polylines header which has 5+
// sibling fields (event_data_qualifier, integrity, time_stamp, etc.).
//
// Truth: only the qm sink should be reached. The asilb1 and asilb2 sinks
// read distinct sibling fields carrying independent clean values.

extern "C" int source_qm();
extern "C" void sink_qm(int);
extern "C" void sink_asilb1(int);
extern "C" void sink_asilb2(int);

struct Fan
{
    int qm;
    int asilb1;
    int asilb2;
};

struct Polylines
{
    int qm;
    int asilb1;
    int asilb2;
};

class Activity
{
public:
    Fan fan_;
    Polylines polylines_;

    __attribute__ ((noinline))

    void Step()
    {
        polylines_.qm = fan_.qm;
        polylines_.asilb1 = fan_.asilb1;
        polylines_.asilb2 = fan_.asilb2;
    }
};

void run()
{
    Activity a;

    a.fan_.qm = source_qm();
    a.fan_.asilb1 = 0;
    a.fan_.asilb2 = 0;

    a.Step();

    sink_qm(a.polylines_.qm);
    sink_asilb1(a.polylines_.asilb1);
    sink_asilb2(a.polylines_.asilb2);
}

// This file is not integrated in the CMakeLists.txt; below run-commands compile it on-the-fly

// RUN: %clang %s -S -emit-llvm -g -w -o %t
// RUN: not --crash %phasar-cli --data-flow-analysis=ide-xtaint --module %t --analysis-config %config/phasar-source-sink-function.json | FileCheck %s
// CHECK: ===== IDEExtendedTaintAnalysis-Results =====
