/* bouchon Linux de tools/emu/emu_midi.c (CoreMIDI) : pas de MIDI */
#include <stdint.h>
int emu_midi_open(int log) { (void)log; return 1; }
void emu_midi_close(void) {}
void emu_midi_send(uint32_t pkt) { (void)pkt; }
int emu_midi_take(uint32_t *pkt) { (void)pkt; return 0; }
void emu_midi_unget(uint32_t pkt) { (void)pkt; }
