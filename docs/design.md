# Simulation

## Goal

Recover an order book after missing events.

## Decision

Apply a contiguous sequence of synthetic order events. Maintain separate bid and ask price maps with FIFO queues, an active-order index, and a snapshot cursor. Reject sequence gaps before mutation. A restored snapshot can replay subsequent events deterministically.

## Constraints

An integer simulation for studying state recovery. A cancellation removes a resting order and a crossing order may match multiple price levels. Inputs are synthetic and the library has no network or execution adapter.

## Verification

Exercise price and time priority, a gap in the input sequence and recovery from a snapshot. Run [the checks](../checks.cpp) with `bash verify.sh`. The optional `bash benchmark.sh` measures the full verification cycle, including tool startup and compilation where applicable.
