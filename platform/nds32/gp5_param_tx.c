#ifdef GP5_HAS_PARAMS
#include "gp5_param_tx.h"
#include "dsp_link.h"
#include "gp5_param_wire.h"
#include "hal/tick.h"

int gp5_params_take(uint32_t *id, uint32_t *value);

#define PARAM_ACK_MS 100u

static uint32_t sequence, pending_id, pending_value, sent_at;
static int supported, pending;

void gp5_param_tx_init(void)
{
    const uint8_t probe[] = { (uint8_t)GP5_PARAM_WIRE_CMD, GP5_PARAM_WIRE_CMD >> 8, GP5_PARAM_WIRE_PROBE, 0 };
    uint8_t reply[GP5_PARAM_WIRE_PROBE], status;
    pending = 0;
    supported = dsp_link_raw(probe, sizeof probe, reply, sizeof reply, 30, &status) == sizeof reply
        && status == 1 && reply[2] == GP5_PARAM_WIRE_PROBE && reply[3] == 0;
}

static void send_pending(void)
{
    uint8_t args[GP5_PARAM_WIRE_SET - 2u] = { GP5_PARAM_WIRE_SET, 0 };
    for (unsigned i = 0; i < 4; i++) {
        args[2 + i] = (uint8_t)(pending_id >> (8 * i));
        args[6 + i] = (uint8_t)(pending_value >> (8 * i));
        args[10 + i] = (uint8_t)(sequence >> (8 * i));
    }
    dsp_link_send(GP5_PARAM_WIRE_CMD, args, sizeof args);
    sent_at = gp5_ms();
}

enum gp5_param_tx_state gp5_param_tx_poll(uint32_t *id)
{
    if (!supported) return GP5_PARAM_TX_LEGACY;
    if (pending) {
        if (dsp_link_param_ack() == sequence) {
            *id = pending_id;
            pending = 0;
            return GP5_PARAM_TX_ACKED;
        }
        if ((uint32_t)(gp5_ms() - sent_at) >= PARAM_ACK_MS) send_pending();
        return GP5_PARAM_TX_WAITING;
    }
    if (!gp5_params_take(&pending_id, &pending_value)) return GP5_PARAM_TX_IDLE;
    /* Keep the request until a matching reply arrives. New edits remain queued. */
    if (++sequence == 0) ++sequence;
    dsp_link_param_expect(sequence);
    pending = 1;
    send_pending();
    return GP5_PARAM_TX_WAITING;
}
#endif
