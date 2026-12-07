// SPDX-License-Identifier: GPL-2.0-or-later
// Execute the frozen v6 RP2040 UF2 in rp2040js and exercise its real USB/I2C
// transport binding.  The I2C peer is deliberately only a register-level
// nRF target model; nRF firmware execution is a separate evidence layer.
'use strict';

const fs = require('fs');
const path = require('path');

const REPO = path.resolve(__dirname, '../../../..');
const EMULATOR = path.join(REPO, 'firmware/tests/emulator');
const R = require(path.join(EMULATOR, 'node_modules/rp2040js'));
const { bootromB1 } = require(path.join(EMULATOR, 'bootrom.cjs'));
const {
  Simulator, ConsoleLogger, LogLevel, DescriptorType, I2CMode,
  getDescriptorPacket, setDeviceAddressPacket, setDeviceConfigurationPacket,
} = R;

const args = process.argv.slice(2);
const uf2Arg = args.find((arg) => !arg.startsWith('--'));
const scenario = (args.find((arg) => arg.startsWith('--scenario=')) ??
                  '--scenario=usb-then-base').split('=')[1];
if (!uf2Arg || !['usb-then-base', 'base-then-usb'].includes(scenario)) {
  console.error('usage: node transport.cjs <v6.uf2> --scenario=usb-then-base|base-then-usb');
  process.exit(2);
}
const uf2Path = path.resolve(process.cwd(), uf2Arg);

const AP_ADDR = 0x42;
const AP_REG_STATUS = 0x00;
const AP_REG_CONTEXT = 0x10;
const AP_REG_REPORT = 0x20;
const AP_STATUS_READY = 1 << 0;
const AP_STATUS_PWR_EN = 1 << 2;
const AP_CONTEXT_USB5_DOWN_ACTIVE = 1 << 0;
const AP_REPORT_KEYBOARD = 1;

let checks = 0;
let failures = 0;
function check(name, condition, detail = '') {
  checks++;
  if (!condition) failures++;
  console.log(`  [${condition ? 'ok' : 'FAIL'}] ${name}${condition || !detail ? '' : ' <- ' + detail}`);
}

function loadUF2(file, rp2040) {
  const data = fs.readFileSync(file);
  let blocks = 0;
  for (let offset = 0; offset + 512 <= data.length; offset += 512) {
    if (data.readUInt32LE(offset) !== 0x0a324655 ||
        data.readUInt32LE(offset + 4) !== 0x9e5d5157) continue;
    const target = data.readUInt32LE(offset + 12);
    const size = data.readUInt32LE(offset + 16);
    rp2040.flash.set(data.subarray(offset + 32, offset + 32 + size),
                     target - 0x10000000);
    blocks++;
  }
  return blocks;
}

const sim = new Simulator();
const mcu = sim.rp2040;
mcu.loadBootrom(bootromB1);
mcu.logger = new ConsoleLogger(LogLevel.Error);
console.log(`v6 RP2040 transport emulation: ${path.basename(uf2Path)} / ${scenario}`);
console.log(`loaded ${loadUF2(uf2Path, mcu)} UF2 blocks`);

// Existing repo-standard rp2040js fidelity shims.  They alter only emulator
// behavior to match documented RP2040 register semantics, never the UF2.
{
  const adc = mcu.adc;
  const original = adc.readUint32.bind(adc);
  adc.readUint32 = (offset) => {
    const value = original(offset);
    if (offset === 0x0c) adc.checkInterrupts();
    return value;
  };
  adc.channelValues[0] = 2048;
  adc.channelValues[1] = 2048;
}
{
  const dma = mcu.dma;
  const original = dma.readUint32.bind(dma);
  dma.readUint32 = (offset) => offset === 0x444 ? 0 : original(offset);
}
for (let pin = 0; pin <= 15; pin++) mcu.gpio[pin].setInputValue(true);
mcu.gpio[16].setInputValue(false); // fabricated active-high TTP223 strap
for (const channel of mcu.dma.channels) {
  const originalStart = channel.start.bind(channel);
  channel.start = () => {
    originalStart();
    if (channel.active && mcu.dma.dreq[channel.treq]) channel.scheduleTransfer();
  };
}

// Register-level nRF I2C peer.  This uses rp2040js's public RPI2C callbacks,
// the same peripheral-level mechanism as its reference integrations.
const i2c = mcu.i2c[1];
// rp2040js 1.3.3 models transactions but omits IC_INTR_MASK writes and the
// initially asserted TX_EMPTY level.  ChibiOS begins each transfer from that
// interrupt, so supply those two documented peripheral semantics here.
{
  const originalWrite = i2c.writeUint32.bind(i2c);
  i2c.writeUint32 = (offset, value) => {
    if (offset === 0x30) {
      i2c.intEnable = value;
      if (i2c.txFIFO.empty) i2c.setInterrupts(1 << 4);
      i2c.checkInterrupts();
      return;
    }
    originalWrite(offset, value);
  };
}
let nrfAttached = scenario === 'base-then-usb';
let nrfReady = scenario === 'base-then-usb';
let repeatedStart = false;
let selectedReg = 0;
let writeBytes = [];
let readIndex = 0;
const i2cWrites = [];
const i2cConnections = [];
const i2cReads = [];

function commitWrite() {
  if (!writeBytes.length) return;
  selectedReg = writeBytes[0];
  i2cWrites.push({ timeUs: sim.clock.micros, bytes: writeBytes.slice() });
  writeBytes = [];
}

i2c.onStart = (restart) => {
  repeatedStart = restart;
  if (restart) commitWrite();
  i2c.completeStart();
};
i2c.onConnect = (address, mode) => {
  i2cConnections.push({ timeUs: sim.clock.micros, address, mode });
  const ack = nrfAttached && address === AP_ADDR;
  if (ack && mode === I2CMode.Write && !repeatedStart) writeBytes = [];
  if (ack && mode === I2CMode.Read) readIndex = 0;
  repeatedStart = false;
  i2c.completeConnect(ack);
};
i2c.onWriteByte = (value) => {
  writeBytes.push(value);
  i2c.completeWrite(nrfAttached);
};
i2c.onReadByte = () => {
  let value = 0;
  if (selectedReg === AP_REG_STATUS) {
    if (readIndex === 0) value = nrfReady ? AP_STATUS_READY | AP_STATUS_PWR_EN : 0;
    else if (readIndex === 1) value = 4; // coarse high battery band
  }
  readIndex++;
  i2cReads.push({ timeUs: sim.clock.micros, selectedReg, value });
  i2c.completeRead(value);
};
i2c.onStop = () => {
  commitWrite();
  i2c.completeStop();
};

// Minimal USB host: enough to configure the real device and capture every HID
// IN report.  The descriptor-continuation workaround is inherited from the
// existing production-UF2 harness and is an rp2040js limitation.
const usb = mcu.usbCtrl;
let resetSeen = false;
let configured = false;
let enumState = 'address';
let ep0Activity = 0;
let configSize = 0;
let configMaxPowerUnits = null;
const configBytes = [];
const interfaces = [];
const usbReports = [];

function parseConfig(bytes) {
  interfaces.length = 0;
  let offset = 0;
  let current = null;
  while (offset + 2 <= bytes.length && bytes[offset] >= 2) {
    const length = bytes[offset];
    const type = bytes[offset + 1];
    if (type === DescriptorType.Interface && length === 9) {
      current = { cls: bytes[offset + 5], proto: bytes[offset + 7], inEp: -1, outEp: -1 };
      interfaces.push(current);
    } else if (type === DescriptorType.Endpoint && length === 7 && current) {
      const address = bytes[offset + 2];
      if (address & 0x80) current.inEp = address & 0x0f;
      else current.outEp = address & 0x0f;
    }
    offset += length;
  }
}
function keyboardInterface() {
  return interfaces.find((entry) => entry.cls === 3 && entry.proto === 1);
}
function rawInterface() {
  return interfaces.find((entry) => entry.cls === 3 && entry.proto === 0 && entry.outEp >= 0);
}

usb.onUSBEnabled = () => usb.resetDevice();
usb.onResetReceived = () => { resetSeen = true; };
usb.onEndpointWrite = (endpoint, buffer) => {
  if (endpoint === 0) ep0Activity++;
  if (endpoint === 0 && buffer.length === 0) {
    if (enumState === 'address') {
      enumState = 'devdesc';
      usb.sendSetupPacket(getDescriptorPacket(DescriptorType.Device, 18));
    } else if (enumState === 'setconf') {
      enumState = 'done';
      configured = true;
    }
    return;
  }
  if (endpoint === 0 && buffer.length > 1) {
    if (enumState === 'devdesc' && buffer[1] === DescriptorType.Device) {
      enumState = 'confhdr';
      usb.sendSetupPacket(getDescriptorPacket(DescriptorType.Configration, 9));
    } else if (enumState === 'confhdr' && buffer.length === 9) {
      configSize = (buffer[3] << 8) | buffer[2];
      configMaxPowerUnits = buffer[8];
      enumState = 'conffull';
      usb.sendSetupPacket(getDescriptorPacket(DescriptorType.Configration, configSize));
    } else if (enumState === 'conffull') {
      configBytes.push(...buffer);
      parseConfig(configBytes);
      if (configBytes.length >= configSize || (keyboardInterface() && rawInterface())) {
        enumState = 'setconf';
        usb.sendSetupPacket(setDeviceConfigurationPacket(1));
      }
    }
    return;
  }
  usbReports.push({ timeUs: sim.clock.micros, endpoint, bytes: Array.from(buffer) });
};
usb.onEndpointRead = () => {};

const CYCLE_NS = 1e9 / 125000000;
const wallStart = Date.now();
let pioTick = 0;
function run(us) {
  const target = sim.clock.nanos + us * 1000;
  while (sim.clock.nanos < target) {
    if (Date.now() - wallStart > 20 * 60 * 1000) throw new Error('wall-clock budget exceeded');
    if (mcu.core.waiting) {
      sim.clock.tick(Math.min(sim.clock.nanosToNextAlarm, target - sim.clock.nanos));
    } else {
      sim.clock.tick(mcu.core.executeInstruction() * CYCLE_NS);
    }
    if ((++pioTick & 3) === 0) {
      if (!mcu.pio[0].stopped) mcu.pio[0].step();
      if (!mcu.pio[1].stopped) mcu.pio[1].step();
    }
  }
}

function enumerateUSB() {
  let attempts = 0;
  let lastActivity = 0;
  for (let step = 0; step < 80 && !configured; step++) {
    run(100000);
    if (resetSeen && enumState === 'address' && ep0Activity === 0 && attempts < 5) {
      attempts++;
      usb.sendSetupPacket(setDeviceAddressPacket(1));
    } else if (ep0Activity > 0 && ep0Activity === lastActivity && step % 5 === 4) {
      if (enumState === 'devdesc') usb.sendSetupPacket(getDescriptorPacket(DescriptorType.Device, 18));
      else if (enumState === 'confhdr') usb.sendSetupPacket(getDescriptorPacket(DescriptorType.Configration, 9));
      else if (enumState === 'conffull') {
        configBytes.length = 0;
        usb.sendSetupPacket(getDescriptorPacket(DescriptorType.Configration, configSize));
      } else if (enumState === 'setconf') usb.sendSetupPacket(setDeviceConfigurationPacket(1));
    }
    lastActivity = ep0Activity;
  }
  for (const dreq of [0, 1, 2, 3, 8, 9, 10, 11]) mcu.dma.setDREQ(dreq);
  run(100000);
}

function reportsSince(index, endpoint = null) {
  return usbReports.slice(index).filter((entry) => endpoint === null || entry.endpoint === endpoint);
}
function keyboardHasUsage(entries, usage) {
  return entries.some((entry) => entry.bytes.slice(2).includes(usage));
}
function isKeyboardRelease(entry) {
  return entry.bytes.length === 8 && entry.bytes.every((byte) => byte === 0);
}
function i2cReportsSince(index, kind = null) {
  return i2cWrites.slice(index).filter((entry) =>
    entry.bytes[0] === AP_REG_REPORT && (kind === null || entry.bytes[1] === kind));
}
function i2cKeyboardHasUsage(entries, usage) {
  return entries.some((entry) => entry.bytes[1] === AP_REPORT_KEYBOARD &&
    entry.bytes[2] === 8 && entry.bytes.slice(5).includes(usage));
}
function contextWritesSince(index) {
  return i2cWrites.slice(index).filter((entry) => entry.bytes[0] === AP_REG_CONTEXT);
}
function pressSW1(down) {
  mcu.gpio[12].setInputValue(!down);
  run(120000);
}

mcu.core.PC = 0x10000000;

if (scenario === 'base-then-usb') {
  console.log('scenario: ready base before USB configuration');
  run(700000);
  const beforeBle = i2cWrites.length;
  pressSW1(true);
  pressSW1(false);
  const preUsbBle = i2cReportsSince(beforeBle, AP_REPORT_KEYBOARD);
  check('ready base carries F13 over I2C before USB is configured',
        i2cKeyboardHasUsage(preUsbBle, 0x68));
  check('CHG_EN is low before USB configuration', !mcu.gpio[24].outputValue);

  enumerateUSB();
  check('USB enumerates while the ready base is attached', configured, `state=${enumState}`);
  check('USB configuration descriptor requests 500 mA', configMaxPowerUnits === 250,
        `${configMaxPowerUnits === null ? 'missing' : configMaxPowerUnits * 2 + ' mA'}`);
  run(100000);
  check('CHG_EN rises after USB 500 mA configuration', !!mcu.gpio[24].outputValue);
  const beforeUsb = usbReports.length;
  const beforeI2c = i2cWrites.length;
  pressSW1(true);
  pressSW1(false);
  const afterUsb = reportsSince(beforeUsb, keyboardInterface().inEp);
  const afterI2c = i2cReportsSince(beforeI2c, AP_REPORT_KEYBOARD);
  check('BLE remains preferred after USB is connected', i2cKeyboardHasUsage(afterI2c, 0x68));
  check('the same F13 press is not duplicated over USB', !keyboardHasUsage(afterUsb, 0x68));
  check('RP2040 tells the aux that USB5_DOWN is active',
        contextWritesSince(beforeI2c).some((entry) => entry.bytes[1] === AP_CONTEXT_USB5_DOWN_ACTIVE));
} else {
  console.log('scenario: standalone USB, then attach and detach base');
  enumerateUSB();
  check('standalone main board enumerates over USB', configured, `state=${enumState}`);
  check('USB configuration descriptor requests 500 mA', configMaxPowerUnits === 250,
        `${configMaxPowerUnits === null ? 'missing' : configMaxPowerUnits * 2 + ' mA'}`);
  run(100000);
  check('CHG_EN rises after USB 500 mA configuration', !!mcu.gpio[24].outputValue);
  const kbdEp = keyboardInterface().inEp;
  let beforeUsb = usbReports.length;
  let beforeI2c;
  pressSW1(true);
  pressSW1(false);
  check('standalone F13 press and release use USB',
        keyboardHasUsage(reportsSince(beforeUsb, kbdEp), 0x68));

  // Hold F13 across the handoff.  This makes both sides observable: USB must
  // receive a release and BLE must receive the currently-held state.
  pressSW1(true);
  run(50000);

  const attachUs = sim.clock.micros;
  const beforeAttachUsb = usbReports.length;
  const beforeAttachI2c = i2cWrites.length;
  nrfAttached = true;
  nrfReady = true;
  run(80000); // AP_STATUS_POLL_MS is 25 ms
  const attachWrites = i2cWrites.slice(beforeAttachI2c);
  const attachLatencyMs = (i2cWrites.slice(beforeAttachI2c)
    .find((entry) => entry.bytes[0] === AP_REG_REPORT)?.timeUs - attachUs) / 1000;
  check('ready base takes over within one 25 ms poll plus emulator scheduling margin',
        Number.isFinite(attachLatencyMs) && attachLatencyMs <= 40,
        `${attachLatencyMs} ms`);
  check('USB receives a release when BLE takes over',
        reportsSince(beforeAttachUsb, kbdEp).some(isKeyboardRelease),
        `I2C=${attachWrites.map((entry) => entry.bytes.map((byte) => byte.toString(16).padStart(2, '0')).join('')).join(' ')} ` +
        `USB=${reportsSince(beforeAttachUsb, kbdEp).map((entry) => entry.bytes.map((byte) => byte.toString(16).padStart(2, '0')).join('')).join(' ')}`);
  check('held F13 is replayed to BLE during takeover',
        i2cKeyboardHasUsage(i2cReportsSince(beforeAttachI2c, AP_REPORT_KEYBOARD), 0x68));

  beforeI2c = i2cWrites.length;
  pressSW1(false);
  check('releasing F13 after takeover sends a BLE release',
        i2cReportsSince(beforeI2c, AP_REPORT_KEYBOARD).some((entry) =>
          entry.bytes.slice(3).every((byte) => byte === 0)));

  beforeUsb = usbReports.length;
  beforeI2c = i2cWrites.length;
  pressSW1(true);
  const blePress = i2cReportsSince(beforeI2c, AP_REPORT_KEYBOARD);
  check('F13 press uses I2C/BLE after takeover', i2cKeyboardHasUsage(blePress, 0x68),
        blePress.map((entry) => entry.bytes.map((byte) => byte.toString(16).padStart(2, '0')).join('')).join(' '));
  check('F13 press is not duplicated over USB',
        !keyboardHasUsage(reportsSince(beforeUsb, kbdEp), 0x68),
        reportsSince(beforeUsb, kbdEp).map((entry) => entry.bytes.map((byte) => byte.toString(16).padStart(2, '0')).join('')).join(' '));

  // Holding a key while readiness disappears must release BLE and replay the
  // current pressed state on USB, avoiding both stuck keys and lost state.
  beforeUsb = usbReports.length;
  beforeI2c = i2cWrites.length;
  nrfReady = false;
  run(80000);
  check('loss of nRF readiness sends BLE keyboard release',
        i2cReportsSince(beforeI2c, AP_REPORT_KEYBOARD).some((entry) =>
          entry.bytes.slice(3).every((byte) => byte === 0)));
  check('held F13 is replayed on USB fallback',
        keyboardHasUsage(reportsSince(beforeUsb, kbdEp), 0x68));
  pressSW1(false);

  nrfAttached = false;
  beforeUsb = usbReports.length;
  pressSW1(true);
  pressSW1(false);
  check('physical detach leaves standalone USB functional',
        keyboardHasUsage(reportsSince(beforeUsb, kbdEp), 0x68));
  check('charging permission is independent of base readiness', !!mcu.gpio[24].outputValue);
}

console.log(`checks: ${checks}  failures: ${failures}`);
if (failures) {
  console.log(`I2C1 connections observed: ${i2cConnections.slice(0, 20).map((entry) =>
    `0x${entry.address.toString(16)}/${entry.mode === I2CMode.Read ? 'R' : 'W'}`).join(' ') || '(none)'}`);
  console.log(`I2C1 mode counts: W=${i2cConnections.filter((entry) => entry.mode === I2CMode.Write).length} ` +
              `R=${i2cConnections.filter((entry) => entry.mode === I2CMode.Read).length}`);
  console.log(`GP18 funcsel=${mcu.gpio[18].functionSelect} GP19 funcsel=${mcu.gpio[19].functionSelect}`);
  console.log(`I2C0 tar=0x${mcu.i2c[0].targetAddress.toString(16)} en=${mcu.i2c[0].enable} ` +
              `I2C1 tar=0x${mcu.i2c[1].targetAddress.toString(16)} en=${mcu.i2c[1].enable}`);
  console.log('recent I2C writes: ' + i2cWrites.slice(-20).map((entry) =>
    entry.bytes.map((byte) => byte.toString(16).padStart(2, '0')).join('')).join(' '));
  console.log('recent USB reports: ' + usbReports.slice(-20).map((entry) =>
    `EP${entry.endpoint}:` + entry.bytes.map((byte) => byte.toString(16).padStart(2, '0')).join('')).join(' '));
  console.log('recent I2C reads: ' + i2cReads.slice(-30).map((entry) =>
    `${entry.selectedReg.toString(16)}:${entry.value.toString(16)}`).join(' '));
}
console.log(failures === 0 ? 'V6 RP2040 TRANSPORT EMULATION: PASS' :
                             'V6 RP2040 TRANSPORT EMULATION: FAIL');
process.exit(failures === 0 ? 0 : 1);
