#ifndef GP5_PARAM_WIRE_H
#define GP5_PARAM_WIRE_H

/* Internal DSP link command. An empty request probes support. A set request
 * carries the parameter id, value and sequence as three little-endian words.
 * The reply returns the sequence after processing the request. */
#define GP5_PARAM_WIRE_CMD 0x7F0Fu
#define GP5_PARAM_WIRE_PROBE 4u
#define GP5_PARAM_WIRE_SET 16u
#define GP5_PARAM_WIRE_ACK 8u

#endif
