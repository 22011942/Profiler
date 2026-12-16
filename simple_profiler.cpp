#include <iostream>
#include <x86intrin.h>
#include <sys/time.h>
#include <vector>
#include <print>


#ifndef PROFILER
#define PROFILER 1
#endif

uint64_t CPUStartTime_;
uint64_t OsStartTime_;

uint64_t returnCPUTimer();
uint64_t EstimateCPUFrequency(uint64_t CPUEnd, uint64_t total);

#if PROFILER

struct TimingData {
    uint64_t timeTaken = 0;
    uint64_t childrenTotal = 0;
    int hitCount = 0;
    const char* name;
};

TimingData data[4096];

void recordEndAndPrint() {
    uint64_t CPUEnd = returnCPUTimer();
    uint64_t total = CPUEnd - CPUStartTime_;

    uint64_t CPUFreq = EstimateCPUFrequency(CPUEnd, total);

    std::println("Total time: {}ms (CPU Freq {})", 1000 * total / CPUFreq, CPUFreq);

    int indx = 0;

    while (data[indx].timeTaken != 0) {

        if (data[indx].childrenTotal > 0) {
            uint64_t subtractedTime = data[indx].timeTaken - data[indx].childrenTotal;
            std::println("{} [{}]: {}, ({:.2f}%, {:.2f}% w/children)", data[indx].name, data[indx].hitCount, data[indx].timeTaken, (double)subtractedTime / (double)total * 100, (double)data[indx].timeTaken / (double)total * 100);
        } else {
            std::println("{} [{}]: {}, ({:.2f}%)", data[indx].name, data[indx].hitCount, data[indx].timeTaken, (double)data[indx].timeTaken / (double)total * 100);
        }

        indx++;
    }
}

struct SimpleProfiler {
    
    SimpleProfiler(const char* name, int counter);

    ~SimpleProfiler();

    SimpleProfiler *parent_ {nullptr};
    uint64_t startTime_;
    uint64_t childrenTotal_ {0};
    int depth_ = 0;
    const char* name_;
    int counter_;
};


SimpleProfiler *ParentGlobal {nullptr};

SimpleProfiler::SimpleProfiler(const char* name, int counter) : name_(name), startTime_(returnCPUTimer()), counter_(counter) {
    parent_ = ParentGlobal;
    ParentGlobal = this;
    depth_++;
}

SimpleProfiler::~SimpleProfiler() {

    uint64_t timeElapsed = returnCPUTimer() - startTime_;
    depth_--;

    if (parent_ != nullptr) {
        parent_->childrenTotal_ += timeElapsed;
    }

    ParentGlobal = parent_;

    if (depth_ == 0) {
        data[counter_].timeTaken += timeElapsed;
    }
    data[counter_].childrenTotal = childrenTotal_;
    data[counter_].hitCount++;
    data[counter_].name = name_;
}


#define NameConcat2(A, B) A##B
#define NameConcat(A, B) NameConcat2(A, B)

#define TimeBlock(name) SimpleProfiler NameConcat(Block, __LINE__)(name, __COUNTER__)

#else

#define TimeBlock(...)

void recordEndAndPrint() {
    uint64_t CPUEnd = returnCPUTimer();
    uint64_t total = CPUEnd - CPUStartTime_;

    uint64_t CPUFreq = EstimateCPUFrequency(CPUEnd, total);

    std::println("Total time: {}ms (CPU Freq {})", 1000 * total / CPUFreq, CPUFreq);
}

#endif

#define TimeFunction TimeBlock(__func__)

uint64_t returnCPUTimer() {
    return __rdtsc();
}

uint64_t GetOSTimerFeq() {
    return 1000000;
}


uint64_t ReadOSTimer() {
    timeval Value;

    gettimeofday(&Value, 0);

    uint64_t Result = GetOSTimerFeq()*(uint64_t)Value.tv_sec + (uint64_t)Value.tv_usec;
    return Result;
}

void recordStart() {
    CPUStartTime_ = returnCPUTimer();
    OsStartTime_ = ReadOSTimer();
}

uint64_t EstimateCPUFrequency(uint64_t CPUEnd, uint64_t total) {
    uint64_t OSFreq = GetOSTimerFeq();
    uint64_t OSElapsed = 0;
    uint64_t OSEnd = 0;

    uint64_t OSWaitTime = OSFreq * 1000 / 1000;

    while (OSElapsed < OSWaitTime) {
        OSEnd = ReadOSTimer();
        OSElapsed = OSEnd - OsStartTime_;
    }
    return OSFreq * total / OSElapsed;
}