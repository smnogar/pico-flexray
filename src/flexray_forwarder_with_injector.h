#ifndef FLEXRAY_FORWARDER_WITH_INJECTOR_H
#define FLEXRAY_FORWARDER_WITH_INJECTOR_H

#include <stdint.h>
#include <stdbool.h>
#include "hardware/pio.h"

// Running counters, reported to the host periodically (see main.c)
typedef struct {
    uint32_t injected;        // frames armed for injection
    uint32_t from_host;       // slots that used a fresh host command
    uint32_t held;            // slots that re-used the last host command
    uint32_t passthrough;     // trigger slots where the original frame went through
    uint32_t skipped_busy;    // injections skipped: DMA busy or stale FIFO data
    uint32_t superseded;      // queued host commands replaced by a newer one
    uint32_t no_template;     // trigger slots without a captured target template
    uint32_t queue_overflow;  // host commands dropped because the queue was full
} injector_stats_t;

void injector_get_stats(injector_stats_t *out);

// Claim the cross-core lock. Call before core 1 starts the streams.
void injector_early_init(void);

// Cache a frame's raw bytes (header+payload+CRC) when rules match
void try_cache_last_target_frame(uint16_t frame_id, uint8_t cycle_count, uint16_t frame_length, uint8_t *captured_bytes);

// Prepare a matching injection while the configured previous frame is still on the bus.
bool prepare_inject_frame(uint16_t frame_id, uint8_t cycle_count);

// Drop any stale preparation before processing a new header.
void discard_prepared_injection(void);

// Start the prepared injection when the trigger frame ends.
void inject_prepared_frame(void);

void setup_forwarder_with_injector(PIO pio,
    uint rx_pin_from_fr1, uint tx_pin_to_fr2,
    uint rx_pin_from_fr2, uint tx_pin_to_fr1,
    uint rx_pin_from_fr3, uint tx_pin_to_fr4,
    uint rx_pin_from_fr4, uint tx_pin_to_fr3);

// Submit a host-provided replacement slice to be used on next matching injection
// bytes must contain only the replacement payload slice; length must equal rule->replace_len
// The override applies when id matches a rule's target_id and (cycle_count & rule->cycle_mask) == rule->cycle_base
bool injector_submit_override(uint16_t id, uint8_t base, uint16_t len, const uint8_t *bytes);

// Enable/disable injection at runtime
void injector_set_enabled(bool enabled);
bool injector_is_enabled(void);


#endif // FLEXRAY_FORWARDER_WITH_INJECTOR_H
