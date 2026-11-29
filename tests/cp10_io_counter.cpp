#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
using namespace ciphersms;
int main(){
    Machine m;
    m.clockDevices(100);
    // Port $7F returns the TH-edge-latched horizontal counter, not a free-running value.
    m.writePort(0x3f,0xdd); // driven low does not latch
    assert(m.readPort(0x7f)==0);
    const auto expected=m.vdp().horizontalCounter();
    m.writePort(0x3f,0xff); // release to input/high latches
    assert(m.readPort(0x7f)==expected);
    m.clockDevices(75);
    assert(m.readPort(0x7f)==expected);
    m.writePort(0x3f,0xdd);
    assert(m.readPort(0x7f)==expected);
    const auto expected2=m.vdp().horizontalCounter();
    m.writePort(0x3f,0xff); // rising edge
    assert(m.readPort(0x7f)==expected2);
    // The Pause button generates NMI once per press, not on held frames.
    m.setPauseButton(true);assert(m.cpu().nmiPending);
    // Executing NMI acknowledge is safe on a standalone no-ROM machine.
    assert(m.stepCpu()==11);assert(m.cpu().pc==0x66);
    m.setPauseButton(true);assert(!m.cpu().nmiPending);
    m.setPauseButton(false);m.setPauseButton(true);
    assert(m.cpu().nmiPending);
    std::cout<<"CP10 H-counter TH latch and edge-triggered Pause NMI PASS\n";
}
