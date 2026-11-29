/* Native-rate adapter: keep the upstream tables and native synthesis in one TU. */
#include "../../third_party/emu2413/emu2413.c"
int16_t ciphersms_opll_native_tick(OPLL *opll) {
    if (opll->am_phase >= (int)(sizeof(am_table) * 64)) opll->am_phase %= sizeof(am_table) * 64;
    if (opll->rhythm_mode) {for(int i=6;i<9;++i)opll->ch_out[i]=0;} else {for(int i=9;i<14;++i)opll->ch_out[i]=0;}
    update_output(opll); mix_output(opll); return opll->mix_out[0];
}
int ciphersms_opll_wave_index(const OPLL_SLOT *slot){return slot->wave_table==wave_table_map[1]?1:0;}
void ciphersms_opll_set_wave(OPLL_SLOT *slot,unsigned index){slot->wave_table=wave_table_map[index];}
