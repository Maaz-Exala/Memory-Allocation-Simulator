#include "MemorySimulator.h"

#include <algorithm>

WaitingQueue::~WaitingQueue() {
    clear();
}

const MemoryRequest* WaitingQueue::front() const {
    return head;
}

void WaitingQueue::enqueue(ProgramId programId, int size) {
    auto* request = new MemoryRequest{programId, size};
    if (tail != nullptr) {
        tail->next = request;
    } else {
        head = request;
    }
    tail = request;
}

void WaitingQueue::dequeue() {
    if (head == nullptr) {
        return;
    }

    MemoryRequest* oldHead = head;
    head = head->next;
    delete oldHead;
    if (head == nullptr) {
        tail = nullptr;
    }
}

void WaitingQueue::clear() {
    while (head != nullptr) {
        dequeue();
    }
}

MemorySimulator::MemorySimulator() : head(new MemoryBlock{0, capacity, 0}) {}

MemorySimulator::~MemorySimulator() {
    clearBlocks();
}

const MemoryBlock* MemorySimulator::blocks() const {
    return head;
}

const MemoryRequest* MemorySimulator::waiting() const {
    return queue.front();
}

MemoryStats MemorySimulator::stats() const {
    MemoryStats result;
    for (const MemoryBlock* block = head; block != nullptr; block = block->next) {
        if (block->programId == 0) {
            result.freeUnits += block->size;
            result.largestFreeBlock = std::max(result.largestFreeBlock, block->size);
        }
    }
    return result;
}

AllocationResult MemorySimulator::request(int size) {
    if (size < 1 || size > capacity) {
        return {0, false};
    }

    ProgramId programId = nextProgramId;
    // Older requests at the front get priority, even if this request could fit now.
    bool allocated = queue.front() == nullptr && allocateFirstFit(programId, size);
    if (!allocated) {
        queue.enqueue(programId, size);
    }
    ++nextProgramId;
    return {programId, allocated};
}

bool MemorySimulator::allocateFirstFit(ProgramId programId, int size) {
    MemoryBlock* block = head;
    while (block != nullptr && (block->programId != 0 || block->size < size)) {
        block = block->next;
    }
    if (block == nullptr) {
        return false;
    }

    if (block->size > size) {
        auto* leftover = new MemoryBlock{
            block->start + size, block->size - size, 0, block, block->next
        };
        if (block->next != nullptr) {
            block->next->previous = leftover;
        }
        block->next = leftover;
        block->size = size;
    }
    block->programId = programId;
    return true;
}

int MemorySimulator::release(ProgramId programId) {
    if (programId == 0) {
        return -1;
    }

    MemoryBlock* block = head;
    while (block != nullptr && block->programId != programId) {
        block = block->next;
    }
    if (block == nullptr) {
        return -1;
    }

    block->programId = 0;
    if (block->previous != nullptr && block->previous->programId == 0) {
        block = block->previous;
        mergeWithNext(block);
    }
    if (block->next != nullptr && block->next->programId == 0) {
        mergeWithNext(block);
    }

    int admitted = 0;
    while (const MemoryRequest* request = queue.front()) {
        if (!allocateFirstFit(request->programId, request->size)) {
            break;
        }
        queue.dequeue();
        ++admitted;
    }
    return admitted;
}

void MemorySimulator::mergeWithNext(MemoryBlock* block) {
    MemoryBlock* neighbor = block->next;
    block->size += neighbor->size;
    block->next = neighbor->next;
    if (block->next != nullptr) {
        block->next->previous = block;
    }
    delete neighbor;
}

void MemorySimulator::clearBlocks() {
    while (head != nullptr) {
        MemoryBlock* oldHead = head;
        head = head->next;
        delete oldHead;
    }
}

void MemorySimulator::reset() {
    auto* initialBlock = new MemoryBlock{0, capacity, 0};
    clearBlocks();
    head = initialBlock;
    queue.clear();
    nextProgramId = 1;
}
