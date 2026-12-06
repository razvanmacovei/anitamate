#!/usr/bin/env python3
"""Standard screenshot jobs for the web v3 pass.
usage: python3 jobs.py <outdir> [route-name ...] > jobs.json ; node shot.mjs jobs.json
Viewports: 1440x900 desktop and 390x844 phone (mobile emulation). Names filter the route list."""
import json, sys
R = [
 ('machine', '/', 'ready'), ('machine-heating', '/', 'heating'), ('machine-brewing', '/', 'brewing'),
 ('machine-done', '/', 'done'), ('machine-standby', '/', 'standby'), ('machine-steam', '/', 'steam'),
 ('machine-water', '/', 'water'), ('machine-fault', '/', 'fault'), ('machine-noscale', '/', 'offline-scale'),
 ('profiles', '/profiles', 'ready'), ('profile-editor', '/profiles/b1f86708-9161-4b87-a7b2-3cedb9d7c244', 'ready'),
 ('profile-new', '/profiles/new', 'ready'),
 ('history', '/history', 'ready'), ('analyzer', '/analyzer', 'ready'), ('statistics', '/statistics', 'ready'),
 ('settings-general', '/settings/general', 'ready'), ('settings-machine', '/settings/machine', 'ready'),
 ('settings-calibration', '/settings/calibration', 'ready'), ('settings-bluetooth', '/settings/bluetooth', 'ready'),
 ('settings-plugins', '/settings/plugins', 'ready'), ('settings-system', '/settings/system', 'ready'),
 ('setup', '/setup', 'ready'), ('not-found', '/nope', 'ready'), ('ui-gallery', '/_ui', 'ready'),
]
out = sys.argv[1]; pick = set(sys.argv[2:])
jobs = []
for w, h, mob in [(1440, 900, False), (390, 844, True)]:
    for n, u, s in R:
        if pick and n not in pick: continue
        live = s in ('brewing', 'done')
        jobs.append(dict(out=f'{out}/{n}-{w}.png', url=u, width=w, height=h, mobile=mob, scale=1,
                         wait=1500 if live else 3000, scenario=s, offset=-14000 if s == 'brewing' else -40000 if s == 'done' else 0))
json.dump(jobs, sys.stdout, indent=1)
