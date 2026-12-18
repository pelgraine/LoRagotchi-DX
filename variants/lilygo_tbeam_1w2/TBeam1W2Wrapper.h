#pragma once

#include <helpers/radiolib/CustomLR2021Wrapper.h>

// CustomLR2021Wrapper with two LR2021 fixes, for the T-Beam 1W2 only (other LR2021 boards
// keep the shared wrapper unchanged). Both come from pelgraine/MeshCore delete-me, where
// they run on the 1W2:
//  - setParams(): the LR2021 only accepts RF/modulation config commands while in STANDBY.
//    Re-configuring while in continuous RX gets silently rejected (-706), which broke hot
//    frequency changes over BLE. So the radio is put in standby first.
//  - doResetAGC(): the base version only puts the radio to sleep. The LR2021 then stays
//    asleep (BUSY held high), and startReceive() never wakes it, because every command
//    first waits for BUSY to go low: each loop pass waited out RadioLib's 1 s BUSY
//    timeout, which made the first contact sync after start-up very slow. So wake it
//    straight after the sleep, as lr11x0ResetAGC() does for the LR1110/LR1121.

class TBeam1W2Wrapper : public CustomLR2021Wrapper {
public:
  TBeam1W2Wrapper(CustomLR2021& radio, mesh::MainBoard& board) : CustomLR2021Wrapper(radio, board) { }

  void setParams(float freq, float bw, uint8_t sf, uint8_t cr) override {
    auto r = (CustomLR2021 *)_radio;
    int16_t status = r->standby();
    if (status != RADIOLIB_ERR_NONE) { MESH_DEBUG_PRINTLN("TBeam1W2Wrapper: standby() -> %d", status); }
    if ((status = r->setFrequency(freq)) != RADIOLIB_ERR_NONE) { MESH_DEBUG_PRINTLN("TBeam1W2Wrapper: setFrequency() -> %d", status); }
    if ((status = r->setSpreadingFactor(sf)) != RADIOLIB_ERR_NONE) { MESH_DEBUG_PRINTLN("TBeam1W2Wrapper: setSpreadingFactor() -> %d", status); }
    if ((status = r->setBandwidth(bw)) != RADIOLIB_ERR_NONE) { MESH_DEBUG_PRINTLN("TBeam1W2Wrapper: setBandwidth() -> %d", status); }
    if ((status = r->setCodingRate(cr)) != RADIOLIB_ERR_NONE) { MESH_DEBUG_PRINTLN("TBeam1W2Wrapper: setCodingRate() -> %d", status); }
    updatePreamble(sf);
    // internal idle() sets STATE_IDLE, which triggers a startReceive() on the next loop
    status = applySideDetectorConfig();
    if (status != RADIOLIB_ERR_NONE) { MESH_DEBUG_PRINTLN("TBeam1W2Wrapper: applySideDetectorConfig() -> %d", status); }
    PacketMillis pm = calcMaxPacketMillis(sf, bw, cr, preambleLengthForSF(sf));
    r->setPreambleMillis(pm.preambleMillis);      // pure in-memory setters, no standby needed
    r->setMaxPayloadMillis(pm.payloadMillis);
  }

protected:
  void doResetAGC() override {
    auto r = (CustomLR2021 *)_radio;
    r->sleep(true, 0);                             // warm sleep (settings kept), as before
    r->standby(RADIOLIB_LR2021_STANDBY_RC, true);  // wake: selects the chip without waiting for BUSY
  }
};
