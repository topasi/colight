# Phase 8: Motorcycle installation

Only after every Phase 7 case passes on the bench.

## Electrical

- [ ] Lamp power taken from the battery through an inline fuse sized from Phase 4 currents (steady + inrush margin), as
      close to the battery as possible.
- [ ] Lamp power is enabled by ignition (ACC drives a relay or high-side switch); nothing stays live with the key off.
- [ ] ACC tap verified ignition-switched; controller fused separately at a small value from its measured current.
- [ ] Controller supply has TVS surge protection and reverse-polarity protection.
- [ ] Wire gauges rated for fuse current, with automotive (thin-wall, high-temperature) wire.
- [ ] Bike signal taps are high-impedance and don't change stock behaviour (re-measure each stock signal with and without the controller connected).
- [ ] Engine cranking test: controller behaviour logged (reset or not); no lamp flashes during start.
- [ ] Charging voltage (~14–14.5 V at revs) measured; no misbehaviour.
- [ ] Key off: quiescent current from the battery measured (should be ~0 from this system).

## Mechanical and environmental

- [ ] Connectors waterproof (sealed automotive connectors), dielectric grease where appropriate.
- [ ] Controller enclosure sealed against water and wash spray; condensation drain or desiccant considered.
- [ ] Mounted with vibration damping; no PCB flex; strain relief on every wire.
- [ ] Clear of heat sources (exhaust, engine); enclosure temperature checked after a long ride.
- [ ] Wiring routed away from moving parts and steering lock-to-lock checked.

## Functional on the bike

- [ ] All Phase 7 cases repeated with real stock signals.
- [ ] Turn-signal timeout tuned to the real flasher rate.
- [ ] Stock functions verified with the controller unplugged.

## Legal

- [ ] Philippine LTO rules on auxiliary lamps, colours (amber/white), flashing and strobing checked before public-road use.
- [ ] Flasher and horn-strobe kept to private areas; horn strobe disabled in the road firmware build.
