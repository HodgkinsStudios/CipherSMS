#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
using namespace ciphersms;
int main(){
    Machine m;
    m.clockDevices(100);
    // Port $7F returns the TH-edge-latched horizontal counter, not a free-running value.
    const auto expected=m.vdp().horizontalCounter();
    m.writePort(0x3f,0xdd); // P1 TH becomes an output driven low (falling edge)
    assert(m.readPort(0x7f)==expected);
    m.clockDevices(75);
    assert(m.readPort(0x7f)==expected);
    m.writePort(0x3f,0xff); // P1 TH floats high
    const auto expected2=m.vdp().horizontalCounter();
    m.writePort(0x3f,0xdd); // next falling edge latches new H count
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
