# MD-380 multimode: memory and flash policy

Apply the proven DVMEGA HR3.27-MM techniques where compatible with
a handheld's voice processing and RF ownership. Reference:
https://github.com/mjwgeek/DVMEGA-Multimode#what-we-left-out-and-what-we-optimized

## Hard boundaries (current RadioFoundry MD-380 linker)

- Application: 0x0800C000..0x080DFFFF (848 KiB).
- Preserve bootloader (first 48 KiB) and stock codec sector 11 (128 KiB).
- Main SRAM: 128 KiB minus the linker reserve of 4 bytes; DMA buffers here.
- CCM: 64 KiB, CPU only, shared with FreeRTOS heap and task stacks.
  No DMA buffers or DMA pointers to stack-allocated memory.
- Keep stack, heap and interrupt reserves visible in every build.
  Do not count all nominal RAM as available workspace.

## Porting policy

1. One active voice mode owns RX/TX codec and frame-processing workspaces.
   Use typed unions sized and aligned for the largest compatible state.
   Keep separate simultaneous RX/TX state where actually required.
   Mode changes must stop producer/consumer tasks, drain or discard queued
   frames, close the air session, reset codec history and then hand over
   workspace ownership. Never overlay live DMR slot/IRQ state.
2. One common PCM queue per direction and one reusable symbol/frame queue
   where lifetimes permit; mode-specific limits remain enforced. Preserve
   sample clocks, timestamps, overflow counters and DMA ownership.
3. Reuse common FEC, CRC, scramblers and symbol filters only when polynomials,
   bit ordering, timing and output are demonstrably equivalent.
4. Keep cold constant tables in flash as const data. Pack sparse or
   narrow values and calculate interleave indices on demand when profiling
   shows enough CPU headroom. Validate every entry against a reference.
   Use CCM for hot CPU-only data only where measurement justifies it.
5. Keep upstream LTO and unused-section elimination, prefer size optimization
   for cold code and measured speed optimization for hot DSP. Retain
   floating point where fixed point would harm codec accuracy.
6. Initially omit unused TCP/IP, web UI, APRS networking and trunking
   from a lean conventional-voice experiment where dependencies permit.
   Preserve analog FM, DMR, calibration, codeplug access, boot/recovery,
   physical PTT safeguards, and useful diagnostics. Do not remove these
   to make the image fit. Trunking can be evaluated separately after voice.
7. Track application flash, main SRAM, CCM, RTOS heap minimum, per-task
   stack high-water marks, per-mode worst-case processing time, and
   frame drops. Compare identical feature sets and compiler versions
   before/after every optimization; keep map files.

## Dual watch (single RF chain)

Preserve dual-watch operation as a design goal, including mixed-mode A/B
channels. Keep two lightweight channel contexts (frequency, mode, channel
filters, scan timers, and only the acquisition metadata that remains
valid across a retune). Keep one active heavy RX/voice workspace and one
TX workspace where lifetimes permit. The radio alternates acquisition
between A and B while idle; it parks on a valid call, holds through
protocol-specific hang time, and resumes watching after release.
PTT selects the configured transmit channel, stops scanning, and takes
exclusive RF and workspace ownership.

Retuning loses over-the-air samples and timing continuity. Reset or
reacquire modem synchronization after a channel switch; do not resume
stale FEC or codec history as though reception were continuous. Choose
dwell times from measured synthesizer lock, modem setup and mode-specific
sync acquisition; do not promise simultaneous reception or gap-free
monitoring. Prioritize uninterrupted active voice over background scanning.
Test mixed analog/digital and digital/digital pairs, late entry, short
calls, priority behavior, PTT and mode-switch races. Measure extra
per-channel RAM and worst-case acquisition latency independently.

## Validation order

Baseline MD-380 UHF image -> PC3 characterization -> P25 conventional
RX -> P25 TX/RX voice -> NXDN -> additional modes -> shared workspace
integration and regression. A small build that links is not evidence
of valid on-air operation. The PC3 bandwidth and HR_C5000 receive path
remain unresolved. Do not distribute or flash the experimental image
until compilation and recovery checks have passed.

The DVMEGA uses AVR PROGMEM and offloads speech codecs to external
endpoints. The MD-380 uses a unified address space and must encode/decode
speech locally; do not copy AVR storage attributes or assume the same
percentage savings. The shared ownership strategy is portable.
