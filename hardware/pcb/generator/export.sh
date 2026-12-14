#!/bin/bash
# Export review and (PRELIMINARY) fabrication outputs for the PULSE carrier. KiCad 9 kicad-cli.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "${1:-$HERE/../../..}" && pwd)
PRJ=$ROOT/hardware/pcb/kicad/pulse_carrier
PCB=$PRJ/pulse_carrier.kicad_pcb
SCH=$PRJ/pulse_carrier.kicad_sch
VAL=$ROOT/hardware/pcb/validation
BOM=$ROOT/hardware/bom
FAB=$ROOT/hardware/pcb/manufacturing/preliminary
mkdir -p "$VAL/renders" "$BOM" "$FAB/gerbers" "$ROOT/hardware/pcb/kicad/outputs"
OUT=$ROOT/hardware/pcb/kicad/outputs
# schematic + board drawings
kicad-cli sch export pdf -o "$OUT/pulse_carrier_schematic.pdf" "$SCH"
kicad-cli pcb export pdf --mode-single -l F.Fab,F.SilkS,Edge.Cuts,F.CrtYd --include-border-title \
  -o "$OUT/pulse_carrier_assembly_top.pdf" "$PCB"
kicad-cli pcb export pdf --mode-single -l B.Fab,B.SilkS,Edge.Cuts,B.CrtYd --mirror --include-border-title \
  -o "$OUT/pulse_carrier_assembly_bottom.pdf" "$PCB"
kicad-cli pcb export pdf --mode-single -l F.Cu,B.Cu,Edge.Cuts,Dwgs.User --include-border-title \
  -o "$OUT/pulse_carrier_fabrication_copper.pdf" "$PCB"
for L in F.Cu B.Cu F.SilkS B.SilkS; do
  kicad-cli pcb export svg --mode-single --fit-page-to-board --exclude-drawing-sheet -l $L,Edge.Cuts \
    -o "$VAL/renders/layer_${L/./_}.svg" "$PCB" >/dev/null
done
# 1:1 fit-check print (front page as seen from the front, back page as seen from the back) with scale bar
python3 "$HERE/make_print.py" "$PCB" /tmp/pulse_print.kicad_pcb
kicad-cli pcb export pdf --mode-single -l F.SilkS,F.Fab,Edge.Cuts --sketch-pads-on-fab-layers --black-and-white -o /tmp/pulse_print_front.pdf \
  /tmp/pulse_print.kicad_pcb >/dev/null
kicad-cli pcb export pdf --mode-single -l B.SilkS,B.Fab,Edge.Cuts --sketch-pads-on-fab-layers --black-and-white --mirror -o /tmp/pulse_print_back.pdf \
  /tmp/pulse_print.kicad_pcb >/dev/null
pdfunite /tmp/pulse_print_front.pdf /tmp/pulse_print_back.pdf "$OUT/pulse_carrier_print_1to1.pdf"
rm -f /tmp/pulse_print*
# BOM (grouped by value + footprint; DNP and BOM-excluded parts listed separately by KiCad fields)
kicad-cli sch export bom --fields "Reference,Value,Footprint,\${QUANTITY},\${DNP},MPN,Note" \
  --labels "Reference,Value,Footprint,Qty,DNP,MPN,Note" --group-by "Value,Footprint,\${DNP}" \
  --ref-range-delimiter "" -o "$BOM/pulse_carrier_bom.csv" "$SCH"
# PRELIMINARY Gerbers + Excellon (2 layers, all holes plated); start from an empty folder
rm -rf "$FAB/gerbers" "$FAB"/*.zip && mkdir -p "$FAB/gerbers"
kicad-cli pcb export gerbers -l F.Cu,B.Cu,F.Mask,B.Mask,F.SilkS,B.SilkS,Edge.Cuts \
  --subtract-soldermask -o "$FAB/gerbers/" "$PCB"
kicad-cli pcb export drill --format excellon --excellon-units mm --excellon-separate-th \
  --generate-map --map-format pdf -o "$FAB/gerbers/" "$PCB"
kicad-cli pcb export pos --format csv --units mm --side both -o "$FAB/pulse_carrier_positions.csv" "$PCB"
# 3D renders
for s in top bottom; do
  xvfb-run -a kicad-cli pcb render --side $s --quality high --background opaque -w 2000 -h 1250 \
    -o "$VAL/renders/pulse_carrier_$s.png" "$PCB" >/dev/null
done
xvfb-run -a kicad-cli pcb render --side top --quality high --background opaque --perspective \
  --rotate "325,0,335" --zoom 0.9 -w 2000 -h 1300 -o "$VAL/renders/pulse_carrier_iso.png" "$PCB" >/dev/null
# PCB Train treats every hole as plated and this board has none unplated: drop the empty NPTH set
if ! grep -q "^X" "$FAB/gerbers/pulse_carrier-NPTH.drl"; then rm -f "$FAB/gerbers/"pulse_carrier-NPTH*; fi
( cd "$FAB/gerbers" && rm -f ../PULSE_carrier_v0.2_PRELIMINARY_gerbers.zip && \
  zip -q ../PULSE_carrier_v0.2_PRELIMINARY_gerbers.zip * )
echo "exports done"
