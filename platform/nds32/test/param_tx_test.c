#include <assert.h>
#include <stdint.h>
#include "dsp_link.h"
#include "gp5_param_tx.h"
#include "gp5_param_wire.h"

static uint32_t now, ack, sent_id, sent_value, sent_sequence, queued_value;
static uint32_t expected_sequence;
static unsigned sends;
static int supports_tracking, queued;

uint32_t gp5_ms(void) { return now; }
void dsp_link_param_expect(uint32_t sequence) { expected_sequence = sequence; ack = 0; }
uint32_t dsp_link_param_ack(void) { return ack; }

int gp5_params_take(uint32_t *id, uint32_t *value)
{
    if (!queued) return 0;
    *id = 2;
    *value = queued_value;
    queued = 0;
    return 1;
}

unsigned dsp_link_raw(const uint8_t *request, unsigned n, uint8_t *reply, unsigned max,
                      unsigned timeout, uint8_t *status)
{
    (void)timeout;
    assert(n == GP5_PARAM_WIRE_PROBE && max == n);
    assert((request[0] | (request[1] << 8)) == GP5_PARAM_WIRE_CMD && request[2] == n && request[3] == 0);
    if (!supports_tracking) { *status = 0x14; return 0; }
    for (unsigned i = 0; i < n; i++) reply[i] = request[i];
    *status = 1;
    return n;
}

static uint32_t read_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

int dsp_link_send(uint16_t cmd, const uint8_t *args, unsigned n)
{
    assert(cmd == GP5_PARAM_WIRE_CMD && n == GP5_PARAM_WIRE_SET - 2u);
    assert(args[0] == GP5_PARAM_WIRE_SET && args[1] == 0);
    sent_id = read_u32(args + 2);
    sent_value = read_u32(args + 6);
    sent_sequence = read_u32(args + 10);
    assert(sent_sequence == expected_sequence);
    sends++;
    return 1;
}

int main(void)
{
    uint32_t id, first_sequence;

    queued = 1;
    queued_value = 0xFFFFFFECu;                       /* -20 as sent on the wire */
    gp5_param_tx_init();
    assert(gp5_param_tx_poll(&id) == GP5_PARAM_TX_LEGACY && sends == 0 && queued);

    supports_tracking = 1;
    now = UINT32_MAX - 49u;
    gp5_param_tx_init();
    ack = 1;                                         /* a replay from an earlier control startup */
    assert(gp5_param_tx_poll(&id) == GP5_PARAM_TX_WAITING && sends == 1);
    assert(sent_id == 2 && sent_value == 0xFFFFFFECu && sent_sequence != 0);
    assert(ack == 0);
    first_sequence = sent_sequence;

    queued = 1;
    queued_value = 31;                               /* an edit while the first request is in flight */
    ack = first_sequence + 17u;
    now += 99u;
    assert(gp5_param_tx_poll(&id) == GP5_PARAM_TX_WAITING && sends == 1 && queued);
    now++;
    assert(gp5_param_tx_poll(&id) == GP5_PARAM_TX_WAITING && sends == 2);
    assert(sent_id == 2 && sent_value == 0xFFFFFFECu && sent_sequence == first_sequence);

    ack = first_sequence;
    assert(gp5_param_tx_poll(&id) == GP5_PARAM_TX_ACKED && id == 2);
    assert(gp5_param_tx_poll(&id) == GP5_PARAM_TX_WAITING && sends == 3);
    assert(sent_id == 2 && sent_value == 31 && sent_sequence != first_sequence);
    assert(gp5_param_tx_poll(&id) == GP5_PARAM_TX_WAITING && sends == 3);
    ack = sent_sequence;
    assert(gp5_param_tx_poll(&id) == GP5_PARAM_TX_ACKED && id == 2);
    assert(gp5_param_tx_poll(&id) == GP5_PARAM_TX_IDLE && sends == 3);
    return 0;
}
