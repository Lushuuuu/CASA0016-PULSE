#!/bin/bash
# Rebuild the PULSE carrier KiCad project from hardware/pcb/generator (KiCad 9 + numpy/scipy required).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "${1:-$HERE/../../..}" && pwd)
PRJ=$ROOT/hardware/pcb/kicad/pulse_carrier
VAL=$ROOT/hardware/pcb/validation
mkdir -p "$VAL"
python3 "$HERE/gen_project.py" "$ROOT"
kicad-cli sch erc --severity-all -o "$VAL/erc-report.txt" "$PRJ/pulse_carrier.kicad_sch"
kicad-cli sch export netlist -o "$VAL/pulse_carrier.net" "$PRJ/pulse_carrier.kicad_sch"
python3 "$HERE/check_netlist.py" "$VAL/pulse_carrier.net"
python3 "$HERE/gen_pcb.py" "$ROOT" "$VAL/pulse_carrier.net"
python3 "$HERE/check_spacing.py" "$PRJ/pulse_carrier.kicad_pcb" 1.5
python3 "$HERE/router.py" "$PRJ/pulse_carrier.kicad_pcb"
kicad-cli pcb drc --schematic-parity --severity-all -o "$VAL/drc-report.txt" "$PRJ/pulse_carrier.kicad_pcb"
kicad-cli pcb drc --format json --severity-all -o "$VAL/drc-pass1.json" "$PRJ/pulse_carrier.kicad_pcb" >/dev/null
python3 "$HERE/cleanup.py" "$PRJ/pulse_carrier.kicad_pcb" "$VAL/drc-pass1.json"
rm -f "$VAL/drc-pass1.json"
kicad-cli pcb drc --schematic-parity --severity-all -o "$VAL/drc-report.txt" "$PRJ/pulse_carrier.kicad_pcb"
kicad-cli pcb drc --schematic-parity --severity-all --format json -o "$VAL/drc-report.json" "$PRJ/pulse_carrier.kicad_pcb" >/dev/null
