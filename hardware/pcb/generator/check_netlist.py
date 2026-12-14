#!/usr/bin/env python3
"""Cross-check a KiCad-exported netlist against design.py (pin -> net)."""
import sys
from sexpr import loads, find, first
import design as D

nl = loads(open(sys.argv[1]).read())
got = {}
for net in find(first(nl, "nets"), "net"):
    name = str(first(net, "name")[1])
    for node in find(net, "node"):
        ref = str(first(node, "ref")[1]); pin = str(first(node, "pin")[1])
        got[(ref, pin)] = name
errors = 0
for p in D.P:
    for pin, net in p["pins"].items():
        g = got.get((p["ref"], pin))
        if net is None:
            if g and not g.startswith("unconnected-"):
                print("NC pin connected:", p["ref"], pin, g); errors += 1
        elif g != D.knet(net):
            print("MISMATCH", p["ref"], pin, "expected", net, "got", g); errors += 1
fp_ok = {str(first(c,'ref')[1]): str(first(c,'footprint')[1]) for c in find(first(nl,'components'),'comp')}
for p in D.P:
    if fp_ok.get(p["ref"]) != p["fp"]:
        print("FOOTPRINT", p["ref"], fp_ok.get(p["ref"]), p["fp"]); errors += 1
print("checked %d pins, %d errors" % (sum(len(p['pins']) for p in D.P), errors))
sys.exit(1 if errors else 0)
