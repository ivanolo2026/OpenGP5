#ifndef GP5_PARAM_TX_H
#define GP5_PARAM_TX_H
#include <stdint.h>

enum gp5_param_tx_state {
    GP5_PARAM_TX_LEGACY, GP5_PARAM_TX_IDLE, GP5_PARAM_TX_WAITING, GP5_PARAM_TX_ACKED
};

/* Probe once when the DSP is ready. An older DSP uses the existing ACK path. */
void gp5_param_tx_init(void);
/* Call from the main loop. On GP5_PARAM_TX_ACKED, id is the confirmed setting. */
enum gp5_param_tx_state gp5_param_tx_poll(uint32_t *id);

#endif
