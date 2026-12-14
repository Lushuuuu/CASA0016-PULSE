# Limitations

What PULSE cannot do, why, what it does about it now, and what would improve it. They are listed in order of how much they affect use.

| Limit | Cause | What PULSE does now | Next step |
|---|---|---|---|
| Tracks at most **3 people** | The LD2450 reports three targets per frame: a hardware limit | Shows three; the LD2412 still senses presence beyond that | A second LD2450 aimed at another sector, or a radar that tracks more targets |
| Works **only while still** | Radar finds people by change; when PULSE moves, the whole room changes | CLEAR restarts tracking at a new spot; the body stands on its grips or a stand | An accelerometer to pause and clear automatically while moving |
| **Ghosts** from reflections | 24 GHz bounces off walls, metal and furniture, and the echo looks like a person | 3-frame confirmation, edge-of-view rule, behind-someone rule, NEAR range | Learn the empty room's reflections at each new position |
| **Still people** can fade | The LD2450 reports still people weakly and less often | Held on screen while the LD2412 still senses someone at that distance | Use the LD2412's per-distance energies, once verified on this module |
| A person **behind another** is missed | A body blocks 24 GHz | Hidden on purpose, otherwise it appears as a ghost | Two units at different angles |
| The two radars **share a band** | Both transmit at 24 GHz about 2 cm apart | Nothing yet | Measure the effect; separate them or take turns |
| **Height** is not measured | Both radars measure floor position or distance only | Figures are drawn at a standard height, and the HELP page says so | A radar with elevation |
| The **INA219** reading is not shown | Removed in the firmware v6 rewrite | Hardware fitted and wired | Firmware v6.4 shows it in the web viewer |
| **LD2450 footprint** on PCB v0.2 is wrong | Its wiring was beep-tested, but its fit was never checked physically before ordering | Connected with its own cable | PCB v0.3 |

Every limit above was found on the real device, apart from the shared-band interference, which is known for 24 GHz radars side by side but has not been measured here.
