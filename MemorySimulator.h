#pragma once

#include <cstdint>

using ProgramId = std::uint64_t;

struct MemoryBlock {
    int start;
    int size;
    ProgramId programId; // Zero means the block is free.
    MemoryBlock* previous = nullptr;
    MemoryBlock* next = nullptr;
};

struct MemoryRequest {
    ProgramId programId;
    int size;
    MemoryRequest* next = nullptr;
};

class WaitingQueue {
public:
    WaitingQueue() = default;
    ~WaitingQueue();
    WaitingQueue(const WaitingQueue&) = delete;
    WaitingQueue& operator=(const WaitingQueue&) = delete;

    const MemoryRequest* front() const;
    void enqueue(ProgramId programId, int size);
    void dequeue();
    void clear();

private:
    MemoryRequest* head = nullptr;
    MemoryRequest* tail = nullptr;
};

struct AllocationResult {
    ProgramId programId;
    bool allocated;
};

struct MemoryStats {
    int freeUnits = 0;
    int largestFreeBlock = 0;
};

class MemorySimulator {
public:
    static constexpr int capacity = 100;

    MemorySimulator();
    ~MemorySimulator();
    MemorySimulator(const MemorySimulator&) = delete;
    MemorySimulator& operator=(const MemorySimulator&) = delete;

    AllocationResult request(int size);
    int release(ProgramId programId); // Number admitted from the queue, or -1 on failure.
    void reset();

    const MemoryBlock* blocks() const;
    const MemoryRequest* waiting() const;
    MemoryStats stats() const;

private:
    MemoryBlock* head;
    WaitingQueue queue;
    ProgramId nextProgramId = 1;

    bool allocateFirstFit(ProgramId programId, int size);
    void mergeWithNext(MemoryBlock* block);
    void clearBlocks();
};
