# kicad_gen — reproducible generator for the PULSE carrier

Requires KiCad 9 (`kicad-cli` and the `pcbnew` Python module), numpy, scipy and xvfb (for 3D renders).

- `design.py`: the single source of truth (parts, pin-to-net map, placement, silkscreen)
- `gen_project.py`: project library, schematic, project file, PCB Train design rules
- `check_netlist.py`: cross-checks KiCad's exported netlist against `design.py`
- `gen_pcb.py`: board outline, footprints, nets (taken from the netlist), zones, keep-outs, silkscreen
- `router.py`: grid A* router (see its docstring); `cleanup.py`: DRC-driven post-route fixes
- `build.sh`: full pipeline with ERC/DRC reports into `hardware/pcb/validation/`
- `export.sh`: PDFs, BOM, renders and PRELIMINARY Gerbers

Once you edit the board by hand in KiCad, the KiCad files become the master.
